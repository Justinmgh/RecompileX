#include "PkgInspector.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>

namespace RxPkg {
namespace {

constexpr std::uint64_t CntHeaderBytes = 0x5a0;
constexpr std::uint64_t FihHeaderBytes = 0x10000;
constexpr std::uint64_t CntEntryBytes = 0x20;
constexpr std::uint32_t CntNameEntryId = 0x0200;
constexpr std::uint32_t MaxEntryCount = 65536;
constexpr std::uint64_t MaxMetadataBytes = 64ull << 20;
constexpr std::uint32_t MaxExtractChunkBytes = 4u << 20;

class IncompleteInput final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class CancelledInput final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

bool Add(std::uint64_t left, std::uint64_t right, std::uint64_t& result) {
    if (right > std::numeric_limits<std::uint64_t>::max() - left) return false;
    result = left + right;
    return true;
}

bool Multiply(std::uint64_t left, std::uint64_t right, std::uint64_t& result) {
    if (left && right > std::numeric_limits<std::uint64_t>::max() / left) return false;
    result = left * right;
    return true;
}

std::uint32_t Be32(const std::uint8_t* bytes) {
    return (static_cast<std::uint32_t>(bytes[0]) << 24) | (static_cast<std::uint32_t>(bytes[1]) << 16) |
           (static_cast<std::uint32_t>(bytes[2]) << 8) | static_cast<std::uint32_t>(bytes[3]);
}

std::uint64_t Be64(const std::uint8_t* bytes) {
    return (static_cast<std::uint64_t>(Be32(bytes)) << 32) | Be32(bytes + 4);
}

std::uint32_t Le32(const std::uint8_t* bytes) {
    return static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8) |
           (static_cast<std::uint32_t>(bytes[2]) << 16) | (static_cast<std::uint32_t>(bytes[3]) << 24);
}

std::uint64_t Le64(const std::uint8_t* bytes) {
    return static_cast<std::uint64_t>(Le32(bytes)) | (static_cast<std::uint64_t>(Le32(bytes + 4)) << 32);
}

void CheckCancelled(const std::atomic_bool* cancelled) {
    if (cancelled && cancelled->load(std::memory_order_acquire)) throw CancelledInput("package operation cancelled");
}

void ReadAt(std::ifstream& input, std::uint64_t offset, std::uint8_t* bytes, std::size_t size, std::uint64_t fileBytes,
            const std::atomic_bool* cancelled) {
    CheckCancelled(cancelled);
    std::uint64_t end = 0;
    if (!Add(offset, size, end) || end > fileBytes || offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
        throw std::runtime_error("package range is outside the file");
    input.clear();
    input.seekg(static_cast<std::streamoff>(offset));
    if (!input) throw std::runtime_error("cannot seek to package metadata");
    input.read(reinterpret_cast<char*>(bytes), static_cast<std::streamsize>(size));
    if (input.gcount() != static_cast<std::streamsize>(size)) throw std::runtime_error("package input ended inside a declared range");
}

std::string FixedAscii(const std::uint8_t* bytes, std::size_t size) {
    std::string result;
    for (std::size_t index = 0; index < size && bytes[index]; ++index) {
        if (bytes[index] < 0x20 || bytes[index] > 0x7e) throw std::runtime_error("package content ID contains non-ASCII bytes");
        result.push_back(static_cast<char>(bytes[index]));
    }
    return result;
}

std::string TitleIdFromContentId(const std::string& contentId) {
    const auto first = contentId.find('-');
    if (first == std::string::npos) return {};
    const auto second = contentId.find('-', first + 1);
    if (second == std::string::npos) return {};
    const auto underscore = contentId.find('_', first + 1);
    if (underscore == std::string::npos || underscore >= second) return {};
    const std::string titleId = contentId.substr(first + 1, underscore - first - 1);
    if (titleId.empty() || titleId.size() > 16 ||
        titleId.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != std::string::npos) return {};
    return titleId;
}

bool Ps4ContentType(std::uint32_t value) {
    return value == 0x1a || value == 0x1b || value == 0x1c || value == 0x1e;
}

ContentClass ClassFor(std::uint32_t type, std::uint32_t flags) {
    if (flags & (0x00100000u | 0x00200000u | 0x40000000u)) return ContentClass::Update;
    if (type == 0x20) return ContentClass::BaseGame;
    if (type == 0x21 || type == 0x22) return ContentClass::Dlc;
    return ContentClass::Unknown;
}

class JsonReader {
public:
    explicit JsonReader(const std::string& source) : source_(source) {}

    std::string StringField(const std::string& wanted) {
        Space();
        Require('{');
        Space();
        std::set<std::string> keys;
        std::string found;
        bool present = false;
        if (Take('}')) return Finish(found);
        for (;;) {
            Space();
            const std::string key = String();
            if (!keys.insert(key).second) Fail("JSON object contains a duplicate key");
            Space();
            Require(':');
            Space();
            if (key == wanted) {
                if (position_ == source_.size() || source_[position_] != '"') Fail("JSON metadata field is not a string");
                found = String();
                present = true;
            } else {
                Value(0);
            }
            Space();
            if (Take('}')) break;
            Require(',');
        }
        Space();
        if (position_ != source_.size()) Fail("JSON metadata contains trailing data");
        if (!present) return {};
        if (found.find_first_of("\r\n\t\0", 0, 4) != std::string::npos) Fail("JSON metadata string contains a control character");
        return found;
    }

private:
    const std::string& source_;
    std::size_t position_ = 0;

    [[noreturn]] void Fail(const char* message) const { throw std::runtime_error(message); }

    void Space() {
        while (position_ < source_.size() && (source_[position_] == ' ' || source_[position_] == '\t' ||
               source_[position_] == '\r' || source_[position_] == '\n')) ++position_;
    }

    bool Take(char value) {
        if (position_ < source_.size() && source_[position_] == value) {
            ++position_;
            return true;
        }
        return false;
    }

    void Require(char value) {
        if (!Take(value)) Fail("JSON metadata syntax is malformed");
    }

    std::uint16_t Hex4() {
        if (source_.size() - position_ < 4) Fail("JSON unicode escape is truncated");
        std::uint16_t value = 0;
        for (unsigned index = 0; index < 4; ++index) {
            const char digit = source_[position_++];
            unsigned nibble = 0;
            if (digit >= '0' && digit <= '9') nibble = static_cast<unsigned>(digit - '0');
            else if (digit >= 'a' && digit <= 'f') nibble = static_cast<unsigned>(digit - 'a') + 10;
            else if (digit >= 'A' && digit <= 'F') nibble = static_cast<unsigned>(digit - 'A') + 10;
            else Fail("JSON unicode escape contains a non-hex digit");
            value = static_cast<std::uint16_t>((static_cast<std::uint32_t>(value) << 4) | nibble);
        }
        return value;
    }

    static void Utf8(std::string& target, std::uint32_t value) {
        if (value <= 0x7f) target.push_back(static_cast<char>(value));
        else if (value <= 0x7ff) {
            target.push_back(static_cast<char>(0xc0 | (value >> 6)));
            target.push_back(static_cast<char>(0x80 | (value & 0x3f)));
        } else if (value <= 0xffff) {
            target.push_back(static_cast<char>(0xe0 | (value >> 12)));
            target.push_back(static_cast<char>(0x80 | ((value >> 6) & 0x3f)));
            target.push_back(static_cast<char>(0x80 | (value & 0x3f)));
        } else {
            target.push_back(static_cast<char>(0xf0 | (value >> 18)));
            target.push_back(static_cast<char>(0x80 | ((value >> 12) & 0x3f)));
            target.push_back(static_cast<char>(0x80 | ((value >> 6) & 0x3f)));
            target.push_back(static_cast<char>(0x80 | (value & 0x3f)));
        }
    }

    std::string String() {
        Require('"');
        std::string result;
        while (position_ < source_.size()) {
            const auto value = static_cast<unsigned char>(source_[position_++]);
            if (value == '"') return result;
            if (value < 0x20) Fail("JSON string contains an unescaped control character");
            if (value != '\\') {
                result.push_back(static_cast<char>(value));
                continue;
            }
            if (position_ == source_.size()) Fail("JSON string escape is truncated");
            const char escape = source_[position_++];
            switch (escape) {
                case '"': result.push_back('"'); break;
                case '\\': result.push_back('\\'); break;
                case '/': result.push_back('/'); break;
                case 'b': result.push_back('\b'); break;
                case 'f': result.push_back('\f'); break;
                case 'n': result.push_back('\n'); break;
                case 'r': result.push_back('\r'); break;
                case 't': result.push_back('\t'); break;
                case 'u': {
                    std::uint32_t codepoint = Hex4();
                    if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
                        if (source_.size() - position_ < 6 || source_[position_] != '\\' || source_[position_ + 1] != 'u')
                            Fail("JSON high surrogate has no low surrogate");
                        position_ += 2;
                        const std::uint32_t low = Hex4();
                        if (low < 0xdc00 || low > 0xdfff) Fail("JSON surrogate pair is invalid");
                        codepoint = 0x10000 + ((codepoint - 0xd800) << 10) + (low - 0xdc00);
                    } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
                        Fail("JSON string contains an unpaired low surrogate");
                    }
                    Utf8(result, codepoint);
                    break;
                }
                default: Fail("JSON string escape is invalid");
            }
        }
        Fail("JSON string is unterminated");
    }

    void Value(unsigned depth) {
        if (depth > 64) Fail("JSON nesting exceeds the supported depth");
        Space();
        if (position_ == source_.size()) Fail("JSON value is truncated");
        if (Take('"')) {
            --position_;
            static_cast<void>(String());
            return;
        }
        if (Take('{')) {
            Space();
            std::set<std::string> keys;
            if (Take('}')) return;
            for (;;) {
                Space();
                const std::string key = String();
                if (!keys.insert(key).second) Fail("JSON object contains a duplicate key");
                Space();
                Require(':');
                Value(depth + 1);
                Space();
                if (Take('}')) return;
                Require(',');
            }
        }
        if (Take('[')) {
            Space();
            if (Take(']')) return;
            for (;;) {
                Value(depth + 1);
                Space();
                if (Take(']')) return;
                Require(',');
            }
        }
        for (const std::string literal : {"true", "false", "null"}) {
            if (source_.compare(position_, literal.size(), literal) == 0) {
                position_ += literal.size();
                return;
            }
        }
        const std::size_t start = position_;
        Take('-');
        if (Take('0')) {
            if (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_]))) Fail("JSON number has a leading zero");
        } else {
            if (position_ == source_.size() || source_[position_] < '1' || source_[position_] > '9') Fail("JSON value syntax is invalid");
            while (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_]))) ++position_;
        }
        if (Take('.')) {
            const std::size_t fraction = position_;
            while (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_]))) ++position_;
            if (fraction == position_) Fail("JSON number fraction is empty");
        }
        if (Take('e') || Take('E')) {
            if (!Take('+')) Take('-');
            const std::size_t exponent = position_;
            while (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_]))) ++position_;
            if (exponent == position_) Fail("JSON number exponent is empty");
        }
        if (start == position_) Fail("JSON value syntax is invalid");
    }

    std::string Finish(const std::string& value) {
        Space();
        if (position_ != source_.size()) Fail("JSON metadata contains trailing data");
        return value;
    }
};

std::string JsonStringField(const std::string& json, const std::string& wanted) {
    return JsonReader(json).StringField(wanted);
}

bool IsOrdinaryArchive(const std::array<std::uint8_t, 512>& prefix, std::size_t count) {
    if (count >= 4 && prefix[0] == 'P' && prefix[1] == 'K' &&
        ((prefix[2] == 3 && prefix[3] == 4) || (prefix[2] == 5 && prefix[3] == 6) ||
         (prefix[2] == 7 && prefix[3] == 8))) return true;
    if (count >= 6 && prefix[0] == 0x37 && prefix[1] == 0x7a && prefix[2] == 0xbc && prefix[3] == 0xaf &&
        prefix[4] == 0x27 && prefix[5] == 0x1c) return true;
    if (count >= 7 && prefix[0] == 'R' && prefix[1] == 'a' && prefix[2] == 'r' && prefix[3] == '!' &&
        prefix[4] == 0x1a && prefix[5] == 0x07 && (prefix[6] == 0x00 || prefix[6] == 0x01)) return true;
    if (count >= 6 && prefix[0] == 0xfd && prefix[1] == '7' && prefix[2] == 'z' && prefix[3] == 'X' &&
        prefix[4] == 'Z' && prefix[5] == 0x00) return true;
    if (count >= 4 && prefix[0] == 0x28 && prefix[1] == 0xb5 && prefix[2] == 0x2f && prefix[3] == 0xfd) return true;
    if (count >= 3 && prefix[0] == 'B' && prefix[1] == 'Z' && prefix[2] == 'h') return true;
    if (count >= 2 && prefix[0] == 0x1f && prefix[1] == 0x8b) return true;
    return count >= 262 && std::equal(prefix.begin() + 257, prefix.begin() + 262, "ustar");
}

std::uint64_t ParseContainer(std::ifstream& input, std::uint64_t fileBytes, std::uint64_t cntOffset, const InspectLimits& limits,
                             Inspection& result) {
    std::array<std::uint8_t, CntHeaderBytes> header{};
    ReadAt(input, cntOffset, header.data(), header.size(), fileBytes, limits.cancelled);
    if (!(header[0] == 0x7f && header[1] == 'C' && header[2] == 'N' && header[3] == 'T'))
        throw std::runtime_error("metadata container signature is invalid");
    const std::uint32_t count = Be32(header.data() + 0x10);
    const std::uint32_t tableOffset = Be32(header.data() + 0x18);
    const std::uint64_t contentType = Be32(header.data() + 0x74);
    const std::uint64_t contentFlags = Be32(header.data() + 0x78);
    result.contentType = static_cast<std::uint32_t>(contentType);
    result.contentFlags = static_cast<std::uint32_t>(contentFlags);
    result.contentId = FixedAscii(header.data() + 0x40, 0x30);
    result.titleId = TitleIdFromContentId(result.contentId);
    if (result.contentId.empty() || result.titleId.empty()) throw std::runtime_error("metadata content ID is missing or malformed");
    result.contentClass = ClassFor(result.contentType, result.contentFlags);
    std::uint64_t containerEnd = 0;
    if (!Add(cntOffset, CntHeaderBytes, containerEnd)) throw std::runtime_error("metadata container header range overflows");
    if (Ps4ContentType(result.contentType)) {
        result.format = PackageFormat::Ps4Package;
        result.state = AccessState::Unsupported;
        result.metadata = AccessState::Accessible;
        result.payload = AccessState::Unsupported;
        result.diagnostic = "recognized PS4 PKG metadata; PS4 package conversion is not supported";
        return containerEnd;
    }
    const std::uint32_t entryLimit = std::min(limits.entries, MaxEntryCount);
    const std::uint64_t metadataLimit = std::min(limits.metadataBytes, MaxMetadataBytes);
    if (count > entryLimit) throw std::runtime_error("metadata entry count exceeds the configured limit");
    if (tableOffset < CntHeaderBytes) throw std::runtime_error("metadata entry table overlaps its header");
    std::uint64_t tableBytes = 0;
    std::uint64_t tableStart = 0;
    std::uint64_t tableEnd = 0;
    if (!Multiply(count, CntEntryBytes, tableBytes) || !Add(cntOffset, tableOffset, tableStart) || !Add(tableStart, tableBytes, tableEnd))
        throw std::runtime_error("metadata entry table range overflows 64-bit offsets");
    if (tableEnd > fileBytes) throw IncompleteInput("metadata entry table is truncated");
    containerEnd = std::max(containerEnd, tableEnd);
    std::uint64_t maxMetadataEnd = 0;
    if (!Add(cntOffset, metadataLimit, maxMetadataEnd)) maxMetadataEnd = std::numeric_limits<std::uint64_t>::max();
    if (tableEnd > maxMetadataEnd) throw std::runtime_error("metadata entry table exceeds the metadata byte limit");
    const std::uint64_t bodyOffset = Be64(header.data() + 0x20);
    const std::uint64_t bodySize = Be64(header.data() + 0x28);
    std::uint64_t bodyStart = 0;
    std::uint64_t bodyEnd = 0;
    if (bodySize) {
        if (!Add(cntOffset, bodyOffset, bodyStart) || !Add(bodyStart, bodySize, bodyEnd))
            throw std::runtime_error("metadata body range overflows");
        if (bodyEnd > fileBytes) throw IncompleteInput("metadata body is truncated");
        containerEnd = std::max(containerEnd, bodyEnd);
    }
    std::vector<std::array<std::uint8_t, CntEntryBytes>> records(count);
    for (std::uint32_t index = 0; index < count; ++index)
        ReadAt(input, tableStart + static_cast<std::uint64_t>(index) * CntEntryBytes, records[index].data(), records[index].size(), fileBytes, limits.cancelled);
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
    result.entries.reserve(count);
    for (const auto& record : records) {
        PackageEntry entry;
        entry.id = Be32(record.data());
        const std::uint32_t nameOffset = Be32(record.data() + 4);
        entry.encrypted = (Be32(record.data() + 8) & 0x80000000u) != 0;
        entry.offset = Be32(record.data() + 16);
        entry.size = Be32(record.data() + 20);
        std::uint64_t stored = entry.size;
        if (entry.encrypted) {
            if (stored > std::numeric_limits<std::uint64_t>::max() - 15) throw std::runtime_error("encrypted metadata entry size overflows");
            stored = (stored + 15) & ~std::uint64_t(15);
        }
        std::uint64_t absolute = 0;
        std::uint64_t end = 0;
        if (!Add(cntOffset, entry.offset, absolute) || !Add(absolute, stored, end)) throw std::runtime_error("metadata entry range overflows");
        if (end > fileBytes) throw IncompleteInput("metadata entry extends beyond the package file");
        containerEnd = std::max(containerEnd, end);
        if (entry.size && bodySize && (absolute < bodyStart || end > bodyEnd))
            throw std::runtime_error("metadata entry is outside its declared body range");
        std::uint64_t headerEnd = 0;
        if (!Add(cntOffset, CntHeaderBytes, headerEnd) || (entry.size && absolute < headerEnd))
            throw std::runtime_error("metadata entry overlaps its container header");
        if (entry.size && (absolute < tableEnd && end > tableStart)) throw std::runtime_error("metadata entry overlaps its entry table");
        if (entry.size) ranges.emplace_back(absolute, end);
        if (nameOffset != 0 && nameOffset > metadataLimit) throw std::runtime_error("metadata name offset exceeds the configured limit");
        result.entries.push_back(std::move(entry));
    }
    std::sort(ranges.begin(), ranges.end());
    for (std::size_t index = 1; index < ranges.size(); ++index)
        if (ranges[index].first < ranges[index - 1].second) throw std::runtime_error("metadata entry ranges overlap");
    const auto names = std::find_if(result.entries.begin(), result.entries.end(), [](const PackageEntry& entry) { return entry.id == CntNameEntryId; });
    if (names != result.entries.end()) {
        if (std::find_if(std::next(names), result.entries.end(), [](const PackageEntry& entry) { return entry.id == CntNameEntryId; }) != result.entries.end())
            throw std::runtime_error("metadata contains duplicate entry-name tables");
        if (names->encrypted) throw std::runtime_error("metadata entry-name table is protected");
        if (names->size > metadataLimit) throw std::runtime_error("metadata entry-name table exceeds the configured limit");
        std::vector<std::uint8_t> namesBytes(static_cast<std::size_t>(names->size));
        ReadAt(input, cntOffset + names->offset, namesBytes.data(), namesBytes.size(), fileBytes, limits.cancelled);
        for (auto& entry : result.entries) {
            if (entry.id == CntNameEntryId) continue;
            const auto& record = records[static_cast<std::size_t>(&entry - result.entries.data())];
            const std::uint32_t nameOffset = Be32(record.data() + 4);
            if (nameOffset == 0) continue;
            if (nameOffset >= namesBytes.size()) throw std::runtime_error("metadata entry name points outside its name table");
            auto end = std::find(namesBytes.begin() + nameOffset, namesBytes.end(), 0);
            if (end == namesBytes.end()) throw std::runtime_error("metadata entry name is not terminated");
            entry.name.assign(namesBytes.begin() + nameOffset, end);
        }
    }
    if (result.format == PackageFormat::Unknown) result.format = PackageFormat::Ps5MetadataContainer;
    if (result.version.empty()) {
        for (const auto& entry : result.entries) {
            const auto slash = entry.name.find_last_of('/');
            const std::string base = slash == std::string::npos ? entry.name : entry.name.substr(slash + 1);
            if (base != "param.json" || entry.encrypted || entry.size > metadataLimit) continue;
            std::vector<std::uint8_t> bytes(static_cast<std::size_t>(entry.size));
            ReadAt(input, cntOffset + entry.offset, bytes.data(), bytes.size(), fileBytes, limits.cancelled);
            const std::string json(bytes.begin(), bytes.end());
            result.version = JsonStringField(json, "contentVersion");
            if (result.version.empty()) result.version = JsonStringField(json, "version");
            break;
        }
    }
    const bool protectedEntries = std::any_of(result.entries.begin(), result.entries.end(), [](const PackageEntry& entry) { return entry.encrypted; });
    result.metadata = protectedEntries ? AccessState::Protected : AccessState::Accessible;
    if (result.format == PackageFormat::Ps5MetadataContainer) {
        result.payload = AccessState::NotPresent;
        result.state = result.metadata;
        result.diagnostic = "metadata-only container; no game payload is present";
    }
    return containerEnd;
}

bool SafeRelativePath(const std::string& name) {
    if (name.empty() || name.front() == '/' || name.back() == '/' || name.find('\\') != std::string::npos ||
        name.find(':') != std::string::npos || name.find('\0') != std::string::npos) return false;
    if (name.find_first_of("\r\n") != std::string::npos) return false;
    std::size_t start = 0;
    while (start <= name.size()) {
        const std::size_t end = name.find('/', start);
        const std::string part = name.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}

std::string JsonTitleId(const std::filesystem::path& path) {
    const auto parameters = path / "sce_sys" / "param.json";
    std::error_code error;
    if (std::filesystem::file_size(parameters, error) > (1ull << 20) || error) return {};
    std::ifstream input(parameters, std::ios::binary);
    if (!input) return {};
    std::string json((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    return JsonStringField(json, "titleId");
}

}

Inspection InspectPackage(const std::filesystem::path& path, const InspectLimits& limits) {
    Inspection result;
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    if (error || !std::filesystem::is_regular_file(status)) {
        result.state = result.metadata = AccessState::Malformed;
        result.payload = AccessState::Unavailable;
        result.diagnostic = "input must be a regular, non-symlink package file";
        return result;
    }
    result.fileBytes = std::filesystem::file_size(path, error);
    if (error) {
        result.state = result.metadata = AccessState::Unavailable;
        result.diagnostic = "cannot determine package file size";
        return result;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        result.state = result.metadata = AccessState::Unavailable;
        result.diagnostic = "cannot open package file for read-only inspection";
        return result;
    }
    std::array<std::uint8_t, 512> prefix{};
    const auto prefixBytes = static_cast<std::size_t>(std::min<std::uint64_t>(prefix.size(), result.fileBytes));
    try {
        if (prefixBytes) ReadAt(input, 0, prefix.data(), prefixBytes, result.fileBytes, limits.cancelled);
    } catch (const CancelledInput& exception) {
        result.state = result.metadata = AccessState::Cancelled;
        result.payload = AccessState::Unavailable;
        result.diagnostic = exception.what();
        return result;
    } catch (const std::exception& exception) {
        result.state = result.metadata = AccessState::Unavailable;
        result.payload = AccessState::Unavailable;
        result.diagnostic = exception.what();
        return result;
    }
    if (IsOrdinaryArchive(prefix, prefixBytes)) {
        result.format = PackageFormat::OrdinaryArchive;
        result.state = result.metadata = result.payload = AccessState::Unsupported;
        result.diagnostic = "ordinary archive detected; not a PS5 package";
        return result;
    }
    if (prefixBytes < 4) {
        result.state = result.metadata = AccessState::Incomplete;
        result.payload = AccessState::Unavailable;
        result.diagnostic = "input is shorter than a package signature";
        return result;
    }
    if (prefix[0] == 0x7f && prefix[1] == 'C' && prefix[2] == 'N' && prefix[3] == 'T') {
        if (result.fileBytes < CntHeaderBytes) {
            result.format = PackageFormat::Ps5MetadataContainer;
            result.state = result.metadata = AccessState::Incomplete;
            result.payload = AccessState::Unavailable;
            result.diagnostic = "recognized CNT metadata container has a truncated header";
            return result;
        }
        try {
            result.metadataOffset = 0;
            static_cast<void>(ParseContainer(input, result.fileBytes, 0, limits, result));
            if (result.format == PackageFormat::Ps4Package) return result;
            result.state = result.metadata;
            return result;
        } catch (const CancelledInput& exception) {
            result.format = PackageFormat::Ps5MetadataContainer;
            result.state = result.metadata = AccessState::Cancelled;
            result.payload = AccessState::Unavailable;
            result.diagnostic = exception.what();
            return result;
        } catch (const IncompleteInput& exception) {
            result.format = PackageFormat::Ps5MetadataContainer;
            result.state = result.metadata = AccessState::Incomplete;
            result.payload = AccessState::Unavailable;
            result.diagnostic = exception.what();
            return result;
        } catch (const std::exception& exception) {
            result.format = PackageFormat::Ps5MetadataContainer;
            result.state = result.metadata = AccessState::Malformed;
            result.payload = AccessState::Unavailable;
            result.diagnostic = exception.what();
            return result;
        }
    }
    const bool lih = prefix[0] == 0x7f && prefix[1] == 'L' && prefix[2] == 'I' && prefix[3] == 'H';
    const bool fih = prefix[0] == 0x7f && prefix[1] == 'F' && prefix[2] == 'I' && prefix[3] == 'H';
    if (!fih && !lih) {
        result.state = result.metadata = AccessState::Unsupported;
        result.payload = AccessState::Unavailable;
        result.diagnostic = "unrecognized package signature; no filename extension was used";
        return result;
    }
    result.format = lih ? PackageFormat::Ps5Patch : PackageFormat::Ps5Finalized;
    const std::uint64_t minimumHeader = lih ? 80 : FihHeaderBytes;
    if (result.fileBytes < minimumHeader) {
        result.state = result.metadata = AccessState::Incomplete;
        result.payload = AccessState::Unavailable;
        result.diagnostic = "recognized PS5 package has a truncated outer header";
        return result;
    }
    try {
        std::array<std::uint8_t, 0x100> header{};
        std::uint64_t cntOffset = 0;
        std::uint64_t cntSize = result.fileBytes;
        std::uint64_t fihOffset = 0;
        std::uint64_t fihSegmentEnd = FihHeaderBytes;
        std::uint64_t cntSegmentEnd = result.fileBytes;
        std::uint64_t siOffset = 0;
        std::uint64_t siEnd = 0;
        bool hasSiSegment = false;
        if (lih) {
            std::array<std::uint8_t, 80> patch{};
            ReadAt(input, 0, patch.data(), patch.size(), result.fileBytes, limits.cancelled);
            fihOffset = Le32(patch.data() + 16);
            const std::uint64_t fihSize = Le64(patch.data() + 40);
            cntOffset = Le64(patch.data() + 48);
            cntSize = Le64(patch.data() + 56);
            siOffset = Le64(patch.data() + 64);
            const std::uint64_t siSize = Le64(patch.data() + 72);
            std::uint64_t fihEnd = 0;
            std::uint64_t cntEnd = 0;
            if (!Add(fihOffset, fihSize, fihEnd) || !Add(cntOffset, cntSize, cntEnd) || !Add(siOffset, siSize, siEnd))
                throw std::runtime_error("patch package segment range overflows");
            if (fihSize < 0x100 || cntSize < CntHeaderBytes) throw std::runtime_error("patch package segment sizes are invalid");
            if (fihEnd > result.fileBytes || cntEnd > result.fileBytes || siEnd > result.fileBytes)
                throw IncompleteInput("patch package segment extends beyond the file");
            fihSegmentEnd = fihEnd;
            cntSegmentEnd = cntEnd;
            hasSiSegment = siSize != 0;
        } else {
            fihOffset = 0;
            ReadAt(input, 0, header.data(), header.size(), result.fileBytes, limits.cancelled);
            cntOffset = Le64(header.data() + 0x58);
        }
        if (fihOffset > result.fileBytes || result.fileBytes - fihOffset < 0x100) throw std::runtime_error("finalized header range is truncated");
        ReadAt(input, fihOffset, header.data(), header.size(), result.fileBytes, limits.cancelled);
        if (!(header[0] == 0x7f && header[1] == 'F' && header[2] == 'I' && header[3] == 'H'))
            throw std::runtime_error("patch package does not reference a valid finalized header");
        result.signedByte = header[5];
        result.formatVersion = static_cast<std::uint16_t>(header[6] | (static_cast<std::uint16_t>(header[7]) << 8));
        const std::uint64_t pfsOffset = Le64(header.data() + 0x10);
        const std::uint64_t pfsSize = Le64(header.data() + 0x18);
        std::uint64_t pfsEnd = 0;
        if (pfsSize == 0 || !Add(pfsOffset, pfsSize, pfsEnd) || pfsOffset < FihHeaderBytes)
            throw std::runtime_error("finalized package payload range is invalid or overflows");
        if (pfsEnd > result.fileBytes) throw IncompleteInput("finalized package payload range extends beyond the file");
        result.payloadOffset = pfsOffset;
        result.payloadBytes = pfsSize;
        if (result.signedByte != 0 && result.signedByte != 0x80) {
            result.state = result.metadata = AccessState::Unsupported;
            result.payload = AccessState::Unsupported;
            result.diagnostic = "recognized PS5 package uses an unsupported finalized-header mode";
            return result;
        }
        if (cntOffset >= result.fileBytes) {
            result.metadataOffset = cntOffset;
            result.metadata = AccessState::Unavailable;
            result.payload = result.signedByte == 0x80 ? AccessState::Protected : AccessState::Unsupported;
            result.state = AccessState::Incomplete;
            result.diagnostic = result.signedByte == 0x80
                ? "retail payload is protected and the CNT metadata segment is missing; input may be incomplete or split"
                : "finalized package CNT metadata is missing; input may be incomplete or a split part";
            return result;
        }
        std::uint64_t cntEnd = 0;
        if (!Add(cntOffset, CntHeaderBytes, cntEnd)) throw std::runtime_error("metadata container offset overflows");
        if (cntEnd > result.fileBytes) throw IncompleteInput("recognized PS5 package metadata container is truncated");
        result.metadataOffset = cntOffset;
        const std::uint64_t containerEnd = ParseContainer(input, result.fileBytes, cntOffset, limits, result);
        if (result.format == PackageFormat::Ps4Package) throw std::runtime_error("PS4 content metadata is embedded in a PS5 header");
        const std::uint64_t finalizedEnd = lih ? fihSegmentEnd : FihHeaderBytes;
        const auto overlaps = [](std::uint64_t firstStart, std::uint64_t firstEnd, std::uint64_t secondStart, std::uint64_t secondEnd) {
            return firstStart < secondEnd && secondStart < firstEnd;
        };
        if (overlaps(pfsOffset, pfsEnd, fihOffset, finalizedEnd))
            throw std::runtime_error("PFS payload overlaps the finalized header segment");
        if (lih && containerEnd > cntSegmentEnd)
            throw std::runtime_error("metadata container extends beyond the declared patch segment");
        if (overlaps(cntOffset, containerEnd, fihOffset, finalizedEnd))
            throw std::runtime_error("metadata container overlaps the finalized header segment");
        if (overlaps(cntOffset, containerEnd, pfsOffset, pfsEnd))
            throw std::runtime_error("metadata container overlaps the PFS payload segment");
        if (lih && hasSiSegment && (overlaps(siOffset, siEnd, fihOffset, finalizedEnd) ||
                                     overlaps(siOffset, siEnd, pfsOffset, pfsEnd) ||
                                     overlaps(siOffset, siEnd, cntOffset, containerEnd)))
            throw std::runtime_error("patch SI segment overlaps another package segment");
        result.format = lih ? PackageFormat::Ps5Patch : PackageFormat::Ps5Finalized;
        result.payload = result.signedByte == 0x80 ? AccessState::Protected : AccessState::Unsupported;
        result.state = result.metadata == AccessState::Protected ? AccessState::Protected : AccessState::Accessible;
        result.diagnostic = result.signedByte == 0x80
            ? "public metadata is readable; retail PFS payload is protected and is not extracted"
            : "public metadata is readable; PFS payload layout is not supported and is not extracted";
        return result;
    } catch (const CancelledInput& exception) {
        result.state = result.metadata = AccessState::Cancelled;
        result.payload = AccessState::Unavailable;
        result.diagnostic = exception.what();
        return result;
    } catch (const IncompleteInput& exception) {
        result.state = result.metadata = AccessState::Incomplete;
        result.payload = AccessState::Unavailable;
        result.diagnostic = exception.what();
        return result;
    } catch (const std::exception& exception) {
        result.state = result.metadata = AccessState::Malformed;
        result.payload = AccessState::Unavailable;
        result.diagnostic = exception.what();
        return result;
    }
}

Extraction ExtractPlaintextMetadata(const std::filesystem::path& path, const std::filesystem::path& output,
                                    const ExtractLimits& limits) {
    if (limits.chunkBytes == 0 || limits.chunkBytes > MaxExtractChunkBytes)
        throw std::runtime_error("extraction chunk size must be between 1 byte and 4 MiB");
    const Inspection inspection = InspectPackage(path, {.cancelled = limits.cancelled});
    if (inspection.state == AccessState::Cancelled) throw std::runtime_error("package operation cancelled");
    if (inspection.format != PackageFormat::Ps5MetadataContainer || inspection.metadata != AccessState::Accessible)
        throw std::runtime_error("only an accessible PS5 CNT metadata container can be extracted without payload processing");
    std::error_code outputError;
    const auto existingOutput = std::filesystem::symlink_status(output, outputError);
    if (!outputError && existingOutput.type() != std::filesystem::file_type::not_found)
        throw std::runtime_error("extraction output already exists");
    if (outputError != std::errc::no_such_file_or_directory && outputError)
        throw std::runtime_error("cannot inspect extraction output path");
    std::vector<const PackageEntry*> entries;
    std::uint64_t total = 0;
    std::set<std::string> paths;
    for (const auto& entry : inspection.entries) {
        if (entry.id == CntNameEntryId) continue;
        if (entry.name.empty()) throw std::runtime_error("metadata has an unnamed entry; refusing partial extraction");
        if (entry.encrypted) throw std::runtime_error("metadata contains protected entries; refusing partial extraction");
        if (!SafeRelativePath(entry.name)) throw std::runtime_error("metadata entry path is unsafe: " + entry.name);
        if (entry.size > limits.entryBytes || entry.size > limits.expandedBytes - std::min(total, limits.expandedBytes))
            throw std::runtime_error("metadata extraction exceeds configured size limits");
        if (!paths.insert(entry.name).second) throw std::runtime_error("metadata contains duplicate output paths");
        total += entry.size;
        entries.push_back(&entry);
    }
    for (const auto& name : paths) {
        std::size_t slash = name.find('/');
        while (slash != std::string::npos) {
            if (paths.contains(name.substr(0, slash))) throw std::runtime_error("metadata file conflicts with a child path");
            slash = name.find('/', slash + 1);
        }
    }
    std::error_code error;
    const auto parent = output.parent_path().empty() ? std::filesystem::current_path() : output.parent_path();
    const auto parentStatus = std::filesystem::symlink_status(parent, error);
    if (error || !std::filesystem::is_directory(parentStatus) || std::filesystem::is_symlink(parentStatus))
        throw std::runtime_error("extraction output parent must be an existing, non-symlink directory");
    error.clear();
    const auto space = std::filesystem::space(parent, error);
    if (error || space.available < total || space.available - total < limits.freeStorageReserve)
        throw std::runtime_error("insufficient free storage for transactional metadata extraction");
    auto stage = output;
    stage += ".rxpkg-stage";
    for (std::uint32_t suffix = 0; std::filesystem::exists(stage); ++suffix) {
        stage = output;
        stage += ".rxpkg-stage-" + std::to_string(suffix + 1);
        if (suffix == 1023) throw std::runtime_error("cannot allocate a unique extraction staging directory");
    }
    if (!std::filesystem::create_directory(stage, error) || error) throw std::runtime_error("cannot create extraction staging directory");
    std::filesystem::permissions(stage, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace, error);
    if (error) {
        std::filesystem::remove_all(stage, error);
        throw std::runtime_error("cannot restrict extraction staging-directory permissions");
    }
    try {
        std::ifstream input(path, std::ios::binary);
        if (!input) throw std::runtime_error("cannot reopen source package for extraction");
        std::vector<std::uint8_t> buffer(limits.chunkBytes);
        std::uint64_t completed = 0;
        for (const auto* entry : entries) {
            CheckCancelled(limits.cancelled);
            const auto destination = stage / std::filesystem::path(entry->name);
            const auto relative = destination.lexically_relative(stage);
            if (relative.empty() || relative.native().starts_with("..")) throw std::runtime_error("metadata entry escapes the extraction staging directory");
            std::filesystem::path cursor = stage;
            for (auto part = relative.begin(); part != relative.end(); ++part) {
                cursor /= *part;
                auto last = part;
                ++last;
                if (last == relative.end()) break;
                if (!std::filesystem::exists(cursor) && !std::filesystem::create_directory(cursor, error))
                    throw std::runtime_error("cannot create a metadata output directory");
                if (error || std::filesystem::is_symlink(std::filesystem::symlink_status(cursor, error)) ||
                    !std::filesystem::is_directory(std::filesystem::symlink_status(cursor, error)))
                    throw std::runtime_error("metadata output path contains a symlink or non-directory component");
            }
            std::ofstream outputFile(destination, std::ios::binary | std::ios::out | std::ios::trunc);
            if (!outputFile) throw std::runtime_error("cannot create a metadata output file");
            std::uint64_t remaining = entry->size;
            std::uint64_t offset = 0;
            while (remaining) {
                CheckCancelled(limits.cancelled);
                const auto amount = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, buffer.size()));
                std::uint64_t absolute = 0;
                std::uint64_t readOffset = 0;
                if (!Add(inspection.metadataOffset, entry->offset, absolute) || !Add(absolute, offset, readOffset))
                    throw std::runtime_error("metadata extraction source offset overflows");
                ReadAt(input, readOffset, buffer.data(), amount, inspection.fileBytes, limits.cancelled);
                outputFile.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(amount));
                if (!outputFile) throw std::runtime_error("metadata output write failed");
                remaining -= amount;
                offset += amount;
                completed += amount;
                if (limits.progress) limits.progress(completed, total);
            }
            outputFile.flush();
            if (!outputFile) throw std::runtime_error("metadata output flush failed");
        }
        CheckCancelled(limits.cancelled);
        std::filesystem::rename(stage, output, error);
        if (error) throw std::runtime_error("cannot commit metadata extraction transaction");
    } catch (...) {
        std::filesystem::remove_all(stage, error);
        throw;
    }
    Extraction result;
    result.directory = output;
    result.files = static_cast<std::uint32_t>(entries.size());
    result.bytes = total;
    result.gameDirectoryReady = ValidateGameDirectory(output, inspection.titleId);
    result.titleId = inspection.titleId;
    return result;
}

bool ValidateGameDirectory(const std::filesystem::path& path, const std::string& expectedTitleId) {
    std::error_code error;
    if (!std::filesystem::is_directory(std::filesystem::symlink_status(path, error)) || error) return false;
    const auto executable = path / "eboot.bin";
    const auto parameters = path / "sce_sys" / "param.json";
    if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(executable, error)) || error ||
        std::filesystem::file_size(executable, error) == 0 || error) return false;
    if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(parameters, error)) || error) return false;
    std::string titleId;
    try {
        titleId = JsonTitleId(path);
    } catch (const std::exception&) {
        return false;
    }
    if (titleId.empty() || titleId.size() > 16 || titleId.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != std::string::npos)
        return false;
    return expectedTitleId.empty() || expectedTitleId == titleId;
}

std::string FormatName(PackageFormat format) {
    switch (format) {
        case PackageFormat::OrdinaryArchive: return "ordinary archive";
        case PackageFormat::Ps4Package: return "PS4 PKG";
        case PackageFormat::Ps5Finalized: return "PS5 finalized PKG";
        case PackageFormat::Ps5Patch: return "PS5 patch PKG";
        case PackageFormat::Ps5MetadataContainer: return "PS5 CNT metadata container";
        default: return "unknown";
    }
}

std::string AccessName(AccessState state) {
    switch (state) {
        case AccessState::Accessible: return "accessible";
        case AccessState::Protected: return "protected";
        case AccessState::Unsupported: return "unsupported";
        case AccessState::Unavailable: return "unavailable";
        case AccessState::Incomplete: return "incomplete";
        case AccessState::Malformed: return "malformed";
        case AccessState::NotPresent: return "not-present";
        case AccessState::Cancelled: return "cancelled";
    }
    return "unknown";
}

std::string ContentClassName(ContentClass value) {
    switch (value) {
        case ContentClass::BaseGame: return "base-game";
        case ContentClass::Update: return "update";
        case ContentClass::Dlc: return "dlc";
        default: return "unknown";
    }
}

}
