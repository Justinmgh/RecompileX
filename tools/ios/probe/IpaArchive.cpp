#include "IpaArchive.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <random>
#include <stdexcept>
#include <cctype>
#include <system_error>
#include <zlib.h>

namespace RxIpa {

namespace {

std::uint16_t U16(const std::vector<std::uint8_t>& data, std::size_t offset) {
    if (offset > data.size() || data.size() - offset < 2) throw std::runtime_error("truncated ZIP field");
    return std::uint16_t(data[offset]) | std::uint16_t(data[offset + 1]) << 8;
}

std::uint32_t U32(const std::vector<std::uint8_t>& data, std::size_t offset) {
    if (offset > data.size() || data.size() - offset < 4) throw std::runtime_error("truncated ZIP field");
    return std::uint32_t(data[offset]) | std::uint32_t(data[offset + 1]) << 8 |
           std::uint32_t(data[offset + 2]) << 16 | std::uint32_t(data[offset + 3]) << 24;
}

void Put16(std::ostream& output, std::uint16_t value) {
    const std::array<char, 2> bytes{char(value), char(value >> 8)};
    output.write(bytes.data(), bytes.size());
}

void Put32(std::ostream& output, std::uint32_t value) {
    const std::array<char, 4> bytes{char(value), char(value >> 8), char(value >> 16), char(value >> 24)};
    output.write(bytes.data(), bytes.size());
}

std::uint16_t NarrowU16(std::uint64_t value, const char* field) {
    if (value > std::numeric_limits<std::uint16_t>::max()) throw std::runtime_error(field);
    return static_cast<std::uint16_t>(value);
}

std::uint32_t NarrowU32(std::uint64_t value, const char* field) {
    if (value > std::numeric_limits<std::uint32_t>::max()) throw std::runtime_error(field);
    return static_cast<std::uint32_t>(value);
}

std::streamsize NarrowStreamSize(std::size_t value, const char* field) {
    if (value > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
        throw std::runtime_error(field);
    return static_cast<std::streamsize>(value);
}

std::uint64_t OutputOffset(std::ofstream& output) {
    const auto position = static_cast<std::streamoff>(output.tellp());
    if (position < 0) throw std::runtime_error("cannot determine temporary ZIP output position");
    return static_cast<std::uint64_t>(position);
}

struct Record {
    std::string path;
    std::uint16_t flags;
    std::uint16_t method;
    std::uint32_t crc;
    std::uint32_t compressed;
    std::uint32_t expanded;
    std::uint32_t local;
    bool directory;
    std::uint32_t mode;
};

void CheckCancelled(const Limits& limits) {
    if (limits.cancelled && limits.cancelled->load(std::memory_order_relaxed))
        throw std::runtime_error("IPA operation cancelled");
}

std::string FoldPath(std::string path) {
    std::transform(path.begin(), path.end(), path.begin(), [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (!path.empty() && path.back() == '/') path.pop_back();
    return path;
}

void ValidatePathSet(const std::vector<std::pair<std::string, bool>>& paths) {
    std::set<std::string> exact;
    std::set<std::string> folded;
    std::map<std::string, bool> kinds;
    for (const auto& [path, directory] : paths) {
        if (!SafePath(path) || !exact.insert(path).second)
            throw std::runtime_error("unsafe or duplicate ZIP path: " + path);
        if (directory != (!path.empty() && path.back() == '/'))
            throw std::runtime_error("ZIP directory flag and path disagree: " + path);
        const auto normalized = FoldPath(path);
        if (!folded.insert(normalized).second)
            throw std::runtime_error("case-insensitive ZIP path collision: " + path);
        kinds.emplace(normalized, directory);
    }
    for (const auto& [path, directory] : kinds) {
        auto separator = path.find('/');
        while (separator != std::string::npos) {
            const auto parent = kinds.find(path.substr(0, separator));
            if (parent != kinds.end() && !parent->second)
                throw std::runtime_error("ZIP file is also used as a parent directory: " + path);
            separator = path.find('/', separator + 1);
        }
        if (!directory && kinds.lower_bound(path + "/") != kinds.end() && kinds.lower_bound(path + "/")->first.starts_with(path + "/"))
            throw std::runtime_error("ZIP file conflicts with a child path: " + path);
    }
}

void ValidateExtra(const std::vector<std::uint8_t>& bytes, std::size_t offset, std::size_t length) {
    const auto end = offset + length;
    if (end > bytes.size()) throw std::runtime_error("truncated ZIP extra field");
    while (offset < end) {
        if (end - offset < 4) throw std::runtime_error("truncated ZIP extra field header");
        const auto identifier = U16(bytes, offset);
        const auto fieldLength = U16(bytes, offset + 2);
        offset += 4;
        if (fieldLength > end - offset) throw std::runtime_error("truncated ZIP extra field data");
        if (identifier == 0x0001) throw std::runtime_error("ZIP64 extra fields are unsupported by the bounded Phase A packager");
        offset += fieldLength;
    }
}

std::vector<std::uint8_t> Inflate(const std::vector<std::uint8_t>& input, std::size_t inputOffset, const Record& record) {
    std::vector<std::uint8_t> output(std::max<std::uint32_t>(record.expanded, 1));
    if (record.method == 0) {
        if (record.compressed != record.expanded) throw std::runtime_error("stored ZIP sizes disagree");
        std::copy_n(input.data() + inputOffset, record.compressed, output.begin());
    } else {
        z_stream stream{};
        if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) throw std::runtime_error("cannot initialize ZIP inflater");
        stream.next_in = const_cast<Bytef*>(input.data() + inputOffset);
        stream.avail_in = record.compressed;
        stream.next_out = output.data();
        stream.avail_out = static_cast<uInt>(output.size());
        const auto status = inflate(&stream, Z_FINISH);
        const bool valid = status == Z_STREAM_END && stream.total_in == record.compressed && stream.total_out == record.expanded;
        inflateEnd(&stream);
        if (!valid) throw std::runtime_error("invalid deflate stream in ZIP entry " + record.path);
    }
    if (crc32(0, output.data(), record.expanded) != record.crc)
        throw std::runtime_error("CRC mismatch in ZIP entry " + record.path);
    output.resize(record.expanded);
    return output;
}

void ValidateMach(const Entry& entry, std::uint32_t expectedType, bool unsignedImage) {
    const auto& bytes = entry.data;
    if (bytes.size() < 32 || U32(bytes, 0) != 0xfeedfacf || U32(bytes, 4) != 0x0100000c ||
        U32(bytes, 8) != 0 || U32(bytes, 12) != expectedType)
        throw std::runtime_error("template contains a non-ARM64 or wrong-type Mach-O: " + entry.path);
    const auto commandsSize = U32(bytes, 20);
    const auto count = U32(bytes, 16);
    if (commandsSize > bytes.size() - 32) throw std::runtime_error("template Mach-O commands exceed file bounds: " + entry.path);
    const std::size_t end = 32ull + commandsSize;
    bool ios = false;
    bool versionCommand = false;
    std::size_t offset = 32;
    for (std::uint32_t index = 0; index < count; ++index) {
        if (commandsSize - (offset - 32) < 8) throw std::runtime_error("truncated template Mach-O command: " + entry.path);
        const auto command = U32(bytes, offset);
        const auto size = U32(bytes, offset + 4);
        if (size < 8 || size > commandsSize - (offset - 32)) throw std::runtime_error("invalid template Mach-O command size: " + entry.path);
        if (command == 0x32) {
            if (versionCommand || size < 24 || (size - 24) % 8 || U32(bytes, offset + 20) != (size - 24) / 8 ||
                U32(bytes, offset + 8) != 2 || U32(bytes, offset + 12) > (18u << 16))
                throw std::runtime_error("template Mach-O is not compatible with iOS 18: " + entry.path);
            ios = true;
            versionCommand = true;
        }
        if (command == 0x24 || command == 0x25 || command == 0x2f || command == 0x30)
            throw std::runtime_error("template Mach-O uses a conflicting legacy platform version command: " + entry.path);
        if (unsignedImage && command == 0x1d) throw std::runtime_error("signed template Mach-O is unsupported: " + entry.path);
        offset += size;
    }
    if (offset != end) throw std::runtime_error("template Mach-O command count and size disagree: " + entry.path);
    if (!ios) throw std::runtime_error("template Mach-O lacks an iPhoneOS build version: " + entry.path);
}

}

bool SafePath(const std::string& path) {
    if (path.empty() || path.front() == '/' || path.front() == '\\' || path.find('\\') != std::string::npos ||
        path.find('\0') != std::string::npos || path.find(':') != std::string::npos) return false;
    const auto length = path.back() == '/' ? path.size() - 1 : path.size();
    if (!length) return false;
    if (path.back() == '/' && path[length - 1] == '/') return false;
    std::size_t start = 0;
    while (start < length) {
        const auto end = path.find('/', start);
        const auto segment = path.substr(start, (end == std::string::npos ? length : std::min(end, length)) - start);
        if (segment.empty() || segment == "." || segment == "..") return false;
        start = end == std::string::npos || end >= length ? length : end + 1;
    }
    return true;
}

std::vector<Entry> Read(const std::filesystem::path& path, Limits limits) {
    CheckCancelled(limits);
    std::error_code statusError;
    const auto status = std::filesystem::symlink_status(path, statusError);
    if (statusError || !std::filesystem::is_regular_file(status))
        throw std::runtime_error("ZIP input must be a regular file, not a symlink or special file");
    const auto size = std::filesystem::file_size(path);
    if (size < 22 || size > limits.archiveBytes || size > std::numeric_limits<std::size_t>::max() ||
        size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
        throw std::runtime_error("ZIP archive size is outside configured bounds");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    std::ifstream file(path, std::ios::binary);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), NarrowStreamSize(bytes.size(), "ZIP archive read length is too large")))
        throw std::runtime_error("cannot read complete ZIP archive");
    const auto searchStart = bytes.size() > 65557 ? bytes.size() - 65557 : 0;
    std::size_t eocd = std::string::npos;
    for (std::size_t pos = bytes.size() - 22;; --pos) {
        if (U32(bytes, pos) == 0x06054b50 && pos + 22ull + U16(bytes, pos + 20) == bytes.size()) { eocd = pos; break; }
        if (pos == searchStart) break;
    }
    if (eocd == std::string::npos) throw std::runtime_error("ZIP end-of-directory record is missing");
    if (U16(bytes, eocd + 4) || U16(bytes, eocd + 6) || U16(bytes, eocd + 8) != U16(bytes, eocd + 10))
        throw std::runtime_error("multi-disk ZIP archives are unsupported");
    const auto count = U16(bytes, eocd + 10);
    const auto centralSize = U32(bytes, eocd + 12);
    const auto centralOffset = U32(bytes, eocd + 16);
    if (count == 0xffff || centralSize == 0xffffffff || centralOffset == 0xffffffff)
        throw std::runtime_error("ZIP64 is not supported by the bounded Phase A packager");
    if (count > limits.entries || std::uint64_t(centralOffset) + centralSize > eocd)
        throw std::runtime_error("ZIP central directory exceeds configured bounds");
    std::vector<Record> records;
    std::vector<std::pair<std::string, bool>> paths;
    std::uint64_t total = 0;
    std::size_t cursor = centralOffset;
    for (std::uint32_t i = 0; i < count; ++i) {
        CheckCancelled(limits);
        if (U32(bytes, cursor) != 0x02014b50) throw std::runtime_error("invalid ZIP central directory record");
        const auto flags = U16(bytes, cursor + 8);
        const auto method = U16(bytes, cursor + 10);
        const auto crc = U32(bytes, cursor + 16);
        const auto compressed = U32(bytes, cursor + 20);
        const auto expanded = U32(bytes, cursor + 24);
        const auto nameLength = U16(bytes, cursor + 28);
        const auto extraLength = U16(bytes, cursor + 30);
        const auto commentLength = U16(bytes, cursor + 32);
        const auto diskStart = U16(bytes, cursor + 34);
        const auto external = U32(bytes, cursor + 38);
        const auto local = U32(bytes, cursor + 42);
        const auto end = std::uint64_t(cursor) + 46 + nameLength + extraLength + commentLength;
        if (end > std::uint64_t(centralOffset) + centralSize) throw std::runtime_error("truncated ZIP central directory name");
        std::string name(reinterpret_cast<const char*>(bytes.data() + cursor + 46), nameLength);
        const bool directory = !name.empty() && name.back() == '/';
        if (diskStart) throw std::runtime_error("multi-disk ZIP entry is unsupported: " + name);
        if (!SafePath(name)) throw std::runtime_error("unsafe ZIP path: " + name);
        paths.emplace_back(name, directory);
        const auto mode = external >> 16;
        const auto type = mode & 0170000;
        if (type && type != 0100000 && type != 0040000) throw std::runtime_error("ZIP symlinks and special files are rejected: " + name);
        if ((type == 0040000 && !directory) || (type == 0100000 && directory))
            throw std::runtime_error("ZIP entry path and file type disagree: " + name);
        const auto allowedFlags = std::uint16_t(0x0808 | (method == 8 ? 0x0006 : 0));
        if ((flags & 1) || (flags & ~allowedFlags) || (method != 0 && method != 8))
            throw std::runtime_error("encrypted, flagged or unsupported ZIP entry: " + name);
        if (expanded > limits.entryBytes || expanded > limits.expandedBytes || total > limits.expandedBytes - expanded)
            throw std::runtime_error("ZIP expanded data exceeds configured bounds");
        ValidateExtra(bytes, cursor + 46 + nameLength, extraLength);
        total += expanded;
        records.push_back({std::move(name), flags, method, crc, compressed, expanded, local, directory, mode});
        cursor = static_cast<std::size_t>(end);
    }
    if (cursor != std::uint64_t(centralOffset) + centralSize) throw std::runtime_error("unexpected bytes in ZIP central directory");
    ValidatePathSet(paths);
    std::vector<Entry> entries;
    entries.reserve(records.size());
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
    for (const auto& record : records) {
        CheckCancelled(limits);
        if (std::uint64_t(record.local) + 30 > centralOffset) throw std::runtime_error("ZIP local header overlaps central directory");
        if (U32(bytes, record.local) != 0x04034b50) throw std::runtime_error("invalid ZIP local header for " + record.path);
        const auto nameLength = U16(bytes, record.local + 26);
        const auto extraLength = U16(bytes, record.local + 28);
        ValidateExtra(bytes, record.local + 30 + nameLength, extraLength);
        const auto offset = std::uint64_t(record.local) + 30 + nameLength + extraLength;
        if (offset + record.compressed > centralOffset) throw std::runtime_error("ZIP data exceeds archive bounds: " + record.path);
        auto rangeEnd = offset + record.compressed;
        const std::string localName(reinterpret_cast<const char*>(bytes.data() + record.local + 30), nameLength);
        if (localName != record.path || U16(bytes, record.local + 6) != record.flags || U16(bytes, record.local + 8) != record.method)
            throw std::runtime_error("ZIP local and central records disagree: " + record.path);
        const auto localCrc = U32(bytes, record.local + 14);
        const auto localCompressed = U32(bytes, record.local + 18);
        const auto localExpanded = U32(bytes, record.local + 22);
        if (localCompressed == 0xffffffff || localExpanded == 0xffffffff ||
            (!(record.flags & 8) && (localCrc != record.crc || localCompressed != record.compressed || localExpanded != record.expanded)) ||
            ((record.flags & 8) && ((localCrc && localCrc != record.crc) ||
             (localCompressed && localCompressed != record.compressed) || (localExpanded && localExpanded != record.expanded))))
            throw std::runtime_error("ZIP local sizes disagree with central directory: " + record.path);
        if (record.flags & 8) {
            std::size_t descriptor = static_cast<std::size_t>(rangeEnd);
            if (descriptor + 16 <= centralOffset && U32(bytes, descriptor) == 0x08074b50 &&
                U32(bytes, descriptor + 4) == record.crc && U32(bytes, descriptor + 8) == record.compressed &&
                U32(bytes, descriptor + 12) == record.expanded) descriptor += 4;
            if (descriptor + 12 > centralOffset || U32(bytes, descriptor) != record.crc ||
                U32(bytes, descriptor + 4) != record.compressed || U32(bytes, descriptor + 8) != record.expanded)
                throw std::runtime_error("invalid ZIP data descriptor: " + record.path);
            rangeEnd = descriptor + 12;
        }
        ranges.emplace_back(record.local, rangeEnd);
        Entry entry{record.path, {}, record.directory};
        if (entry.directory && record.expanded) throw std::runtime_error("ZIP directory contains data: " + record.path);
        entry.data = Inflate(bytes, offset, record);
        entry.mode = (record.directory ? 0040000u : 0100000u) | (record.mode & 0777u);
        entries.push_back(std::move(entry));
    }
    std::sort(ranges.begin(), ranges.end());
    for (std::size_t index = 1; index < ranges.size(); ++index)
        if (ranges[index].first < ranges[index - 1].second) throw std::runtime_error("overlapping ZIP entry records");
    return entries;
}

Template ValidateApplicationTemplate(const std::vector<Entry>& entries, const std::string& bundleIdentifier,
                                     const std::string& executableName,
                                     const std::vector<std::string>& requiredFiles) {
    if (bundleIdentifier.empty() || bundleIdentifier.find('/') != std::string::npos ||
        !SafePath(executableName) || executableName.find('/') != std::string::npos)
        throw std::runtime_error("template bundle identifier or executable name is invalid");
    std::vector<std::string> roots;
    std::set<std::string> paths;
    std::vector<std::pair<std::string, bool>> pathTypes;
    for (const auto& entry : entries) {
        paths.insert(entry.path);
        pathTypes.emplace_back(entry.path, entry.directory);
        if (entry.path.starts_with("Payload/") && entry.path.ends_with(".app/Info.plist") && !entry.directory)
            roots.push_back(entry.path.substr(0, entry.path.size() - std::string("Info.plist").size()));
    }
    ValidatePathSet(pathTypes);
    if (roots.size() != 1) throw std::runtime_error("template must contain exactly one application in Payload");
    Template result{roots.front(), roots.front() + executableName, {}};
    const auto executable = std::find_if(entries.begin(), entries.end(), [&](const Entry& entry) { return entry.path == result.executablePath; });
    if (executable == entries.end()) throw std::runtime_error("template lacks the app executable");
    if ((executable->mode & 0111) == 0) throw std::runtime_error("template app executable lacks executable permissions");
    ValidateMach(*executable, 2, true);
    for (const auto& required : requiredFiles) {
        if (!SafePath(required) || required.back() == '/') throw std::runtime_error("required template path is invalid: " + required);
        const auto path = result.appRoot + required;
        if (std::none_of(entries.begin(), entries.end(), [&](const Entry& entry) { return entry.path == path && !entry.directory; }))
            throw std::runtime_error("template is missing required file: " + path);
    }
    const auto signature = result.appRoot + "_CodeSignature/CodeResources";
    const auto provision = result.appRoot + "embedded.mobileprovision";
    if (paths.contains(signature) || paths.contains(provision)) throw std::runtime_error("signed or provisioned template is unsupported");
    return result;
}

Template ValidateTemplate(const std::vector<Entry>& entries, const std::string& bundleIdentifier,
                          const std::string& executableName) {
    if (bundleIdentifier != "com.recompilex.RxProbe" || executableName != "RxProbe")
        throw std::runtime_error("template bundle metadata does not identify the unsigned RxProbe application");
    auto result = ValidateApplicationTemplate(entries, bundleIdentifier, executableName,
        {"Frameworks/RxReference.framework/RxReference"});
    result.referencePath = result.appRoot + "Frameworks/RxReference.framework/RxReference";
    const auto reference = std::find_if(entries.begin(), entries.end(), [&](const Entry& entry) { return entry.path == result.referencePath; });
    if (reference == entries.end()) throw std::runtime_error("template lacks bundled RxReference");
    ValidateMach(*reference, 6, false);
    return result;
}

void Write(const std::filesystem::path& path, const std::vector<Entry>& entries, Limits limits) {
    CheckCancelled(limits);
    if (entries.size() > limits.entries) throw std::runtime_error("too many entries for ZIP output");
    if (entries.size() > 65535) throw std::runtime_error("ZIP64 output is not supported by the Phase A packager");
    if (std::filesystem::exists(path)) throw std::runtime_error("refusing to overwrite existing IPA output");
    struct OutputRecord { std::string path; std::uint32_t crc; std::uint32_t size; std::uint32_t offset; bool directory; std::uint32_t mode; };
    std::vector<OutputRecord> records;
    std::vector<std::pair<std::string, bool>> paths;
    paths.reserve(entries.size());
    for (const auto& entry : entries) paths.emplace_back(entry.path, entry.directory);
    ValidatePathSet(paths);
    std::uint64_t total = 0;
    for (const auto& entry : entries) {
        CheckCancelled(limits);
        if (entry.data.size() > limits.entryBytes || entry.data.size() > limits.expandedBytes ||
            total > limits.expandedBytes - entry.data.size() || entry.data.size() > 0xffffffffu)
            throw std::runtime_error("invalid or oversized IPA entry: " + entry.path);
        if (entry.directory && !entry.data.empty()) throw std::runtime_error("ZIP directory contains data: " + entry.path);
        total += entry.data.size();
    }
    const auto parent = path.has_parent_path() ? path.parent_path() : std::filesystem::current_path();
    std::random_device random;
    std::filesystem::path temporaryDirectory;
    for (unsigned attempt = 0; attempt < 8; ++attempt) {
        temporaryDirectory = parent / (".recompilex-tmp-" + std::to_string(random()) + "-" +
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::error_code createError;
        if (std::filesystem::create_directory(temporaryDirectory, createError)) break;
        if (attempt == 7 || (createError && createError != std::errc::file_exists))
            throw std::runtime_error("cannot create a private temporary IPA directory");
        temporaryDirectory.clear();
    }
    if (temporaryDirectory.empty()) throw std::runtime_error("cannot create a private temporary IPA directory");
    std::error_code permissionsError;
    std::filesystem::permissions(temporaryDirectory, std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace, permissionsError);
    if (permissionsError) {
        std::error_code cleanupError;
        std::filesystem::remove_all(temporaryDirectory, cleanupError);
        throw std::runtime_error("cannot restrict temporary IPA directory permissions: " + permissionsError.message());
    }
    std::filesystem::path temporary;
    std::ofstream output;
    try {
        temporary = temporaryDirectory / "archive.tmp";
        output.open(temporary, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("cannot create temporary IPA archive");
        for (const auto& entry : entries) {
            CheckCancelled(limits);
            const auto name = entry.path;
            if (!SafePath(name) || name.size() > 65535 || entry.data.size() > limits.entryBytes ||
                entry.data.size() > limits.expandedBytes || entry.data.size() > 0xffffffffu)
                throw std::runtime_error("invalid or oversized IPA entry: " + name);
            if (entry.directory && !entry.data.empty()) throw std::runtime_error("ZIP directory contains data: " + name);
            const auto offset = OutputOffset(output);
            if (offset > 0xffffffffu) throw std::runtime_error("ZIP64 output is not supported by the Phase A packager");
            const auto crc = crc32(0, entry.data.data(), static_cast<uInt>(entry.data.size()));
            const auto crcValue = static_cast<std::uint32_t>(crc);
            const auto entrySize = NarrowU32(entry.data.size(), "ZIP entry size exceeds the ZIP32 limit");
            const auto nameLength = NarrowU16(name.size(), "ZIP entry name exceeds the ZIP32 limit");
            Put32(output, 0x04034b50); Put16(output, 20); Put16(output, 0x0800); Put16(output, 0);
            Put16(output, 0); Put16(output, 0); Put32(output, crcValue); Put32(output, entrySize);
            Put32(output, entrySize); Put16(output, nameLength); Put16(output, 0);
            output.write(name.data(), NarrowStreamSize(name.size(), "ZIP entry name is too large to write"));
            output.write(reinterpret_cast<const char*>(entry.data.data()), NarrowStreamSize(entry.data.size(), "ZIP entry data is too large to write"));
            if (OutputOffset(output) > limits.archiveBytes)
                throw std::runtime_error("ZIP output exceeds configured archive bound");
            const auto defaultMode = entry.directory ? 0040755u : 0100644u;
            const auto mode = (entry.directory ? 0040000u : 0100000u) | ((entry.mode ? entry.mode : defaultMode) & 0777u);
            records.push_back({name, crcValue, entrySize, NarrowU32(offset, "ZIP entry offset exceeds the ZIP32 limit"), entry.directory, mode});
        }
        const auto centralOffset = OutputOffset(output);
        CheckCancelled(limits);
        for (const auto& record : records) {
            Put32(output, 0x02014b50); Put16(output, 0x0314); Put16(output, 20); Put16(output, 0x0800); Put16(output, 0);
            Put16(output, 0); Put16(output, 0); Put32(output, record.crc); Put32(output, record.size); Put32(output, record.size);
            Put16(output, NarrowU16(record.path.size(), "ZIP entry name exceeds the ZIP32 limit")); Put16(output, 0); Put16(output, 0); Put16(output, 0); Put16(output, 0);
            Put32(output, record.mode << 16); Put32(output, record.offset);
            output.write(record.path.data(), NarrowStreamSize(record.path.size(), "ZIP entry name is too large to write"));
        }
        const auto centralSize = OutputOffset(output) - centralOffset;
        if (records.size() > 65535 || centralOffset > 0xffffffffu || centralSize > 0xffffffffu)
            throw std::runtime_error("ZIP64 output is not supported by the Phase A packager");
        if (OutputOffset(output) + 22 > limits.archiveBytes)
            throw std::runtime_error("ZIP output exceeds configured archive bound");
        const auto recordCount = NarrowU16(records.size(), "too many entries for ZIP32 output");
        const auto centralSize32 = NarrowU32(centralSize, "ZIP central directory exceeds the ZIP32 limit");
        const auto centralOffset32 = NarrowU32(centralOffset, "ZIP central directory offset exceeds the ZIP32 limit");
        Put32(output, 0x06054b50); Put16(output, 0); Put16(output, 0); Put16(output, recordCount);
        Put16(output, recordCount); Put32(output, centralSize32); Put32(output, centralOffset32); Put16(output, 0);
        output.flush();
        if (!output || OutputOffset(output) > limits.archiveBytes)
            throw std::runtime_error("failed writing bounded temporary IPA archive");
        CheckCancelled(limits);
        output.close();
        std::filesystem::create_hard_link(temporary, path);
        std::error_code removeError;
        std::filesystem::remove_all(temporaryDirectory, removeError);
        if (removeError) {
            std::error_code rollbackError;
            std::filesystem::remove(path, rollbackError);
            if (rollbackError)
                throw std::runtime_error("cannot clean temporary IPA output or roll back the completed archive");
            throw std::runtime_error("cannot clean temporary IPA output: " + removeError.message());
        }
    } catch (...) {
        output.close();
        std::error_code cleanupError;
        std::filesystem::remove_all(temporaryDirectory, cleanupError);
        if (cleanupError) throw std::runtime_error("failed to clean temporary IPA directory: " + cleanupError.message());
        throw;
    }
}

void Replace(std::vector<Entry>& entries, Entry replacement, Limits limits) {
    CheckCancelled(limits);
    if (!SafePath(replacement.path)) throw std::runtime_error("unsafe replacement path");
    auto found = std::find_if(entries.begin(), entries.end(), [&](const Entry& entry) {
        CheckCancelled(limits);
        return entry.path == replacement.path;
    });
    if (found == entries.end()) entries.push_back(std::move(replacement));
    else {
        if (!replacement.mode) replacement.mode = found->mode;
        *found = std::move(replacement);
    }
    if (entries.size() > limits.entries) throw std::runtime_error("too many IPA entries");
    std::uint64_t total = 0;
    for (const auto& entry : entries) {
        CheckCancelled(limits);
        if (entry.data.size() > limits.entryBytes || entry.data.size() > limits.expandedBytes ||
            total > limits.expandedBytes - entry.data.size())
            throw std::runtime_error("IPA contents exceed configured bounds");
        total += entry.data.size();
    }
}

}
