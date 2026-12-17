#include "SelfUnwrap.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <tuple>
#include <string_view>

namespace RxConvert {

namespace {

using Int = __int128;

constexpr Int SelfMagic = 0x1D3D154F;
constexpr Int SelfMagicKernel = 0xEEF51454;
constexpr std::size_t RecordOffset = 0x40;
constexpr std::size_t RecordSize = 0x20;
constexpr Int RecordHasSegment = 0x800;
constexpr int RecordSegmentShift = 20;
constexpr Int FirstRegion = 0x400;
constexpr Int MaxAlignmentPadding = 64ll * 1024 * 1024;
constexpr Int MaxOutputFactor = 4;
constexpr Int MinOutputLimit = 256ll * 1024 * 1024;
constexpr Int PtNull = 0;
constexpr Int PtLoad = 1;
constexpr Int PtDynamic = 2;
constexpr Int PtInterp = 3;
constexpr Int PtNote = 4;
constexpr Int PtPhdr = 6;
constexpr Int PtTls = 7;
constexpr Int PtSceVersion = 0x6FFFFF01;
constexpr Int PfX = 1;
constexpr double EntropyLimit = 7.5;
constexpr Int EntropySample = 0x10000;
constexpr Int EntropyLarge = 0x1000;

using Bytes = std::span<const std::uint8_t>;

std::string Decimal(Int value) {
    if (value == 0) return "0";
    const bool negative = value < 0;
    unsigned __int128 magnitude = negative ? static_cast<unsigned __int128>(-(value + 1)) + 1 : static_cast<unsigned __int128>(value);
    std::string digits;
    while (magnitude) {
        digits.push_back(static_cast<char>('0' + static_cast<int>(magnitude % 10)));
        magnitude /= 10;
    }
    if (negative) digits.push_back('-');
    std::reverse(digits.begin(), digits.end());
    return digits;
}

std::string Hex(Int value, std::size_t width = 0) {
    const bool negative = value < 0;
    unsigned __int128 magnitude = negative ? static_cast<unsigned __int128>(-(value + 1)) + 1 : static_cast<unsigned __int128>(value);
    std::string digits;
    do {
        digits.push_back("0123456789abcdef"[static_cast<int>(magnitude & 15)]);
        magnitude >>= 4;
    } while (magnitude);
    std::reverse(digits.begin(), digits.end());
    std::string prefix = negative ? "-0x" : "0x";
    if (prefix.size() + digits.size() < width) digits.insert(0, width - prefix.size() - digits.size(), '0');
    return prefix + digits;
}

std::string Padded(const std::string& text, std::size_t width, bool left) {
    if (text.size() >= width) return text;
    return left ? text + std::string(width - text.size(), ' ') : std::string(width - text.size(), ' ') + text;
}

Int PyMod(Int value, Int divisor) {
    Int result = value % divisor;
    if (result != 0 && ((result < 0) != (divisor < 0))) result += divisor;
    return result;
}

bool PowerOfTwo(Int value) {
    return value && (value & (value - 1)) == 0;
}

std::uint64_t U64(Bytes bytes, std::size_t offset) {
    std::uint64_t value = 0;
    for (int index = 7; index >= 0; --index) value = (value << 8) | bytes[offset + static_cast<std::size_t>(index)];
    return value;
}

std::uint32_t U32(Bytes bytes, std::size_t offset) {
    return std::uint32_t(bytes[offset]) | std::uint32_t(bytes[offset + 1]) << 8 | std::uint32_t(bytes[offset + 2]) << 16 |
           std::uint32_t(bytes[offset + 3]) << 24;
}

std::uint16_t U16(Bytes bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset] | bytes[offset + 1] << 8);
}

void Put(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint64_t value, int width) {
    if (offset > bytes.size() || bytes.size() - offset < static_cast<std::size_t>(width)) throw SelfRefused("pack_into requires a larger buffer");
    for (int index = 0; index < width; ++index) bytes[offset + static_cast<std::size_t>(index)] = static_cast<std::uint8_t>(value >> (8 * index));
}

std::uint64_t Unsigned(Int value) {
    if (value < 0 || value > static_cast<Int>(UINT64_MAX)) throw SelfRefused("value out of range for an ELF64 field");
    return static_cast<std::uint64_t>(value);
}

struct Header {
    Int index = 0;
    Int type = 0;
    Int flags = 0;
    Int offset = 0;
    Int vaddr = 0;
    Int size = 0;
    Int memory = 0;
    Int align = 0;
    Int source = 0;
    Int newOffset = 0;
    int host = -1;
    int container = -1;
};

struct Record {
    Int flags = 0;
    Int segment = 0;
    Int size = 0;
};

struct Region {
    Int old = 0;
    Int size = 0;
    Int vaddr = 0;
    Int align = 0;
    Int newOffset = 0;
};

[[noreturn]] void Refuse(const std::string& message) {
    throw SelfRefused(message);
}

std::vector<Record> ReadRecords(Bytes data) {
    std::vector<Record> records;
    const Int length = static_cast<Int>(data.size());
    for (std::size_t offset = RecordOffset; offset + RecordSize <= static_cast<std::size_t>(FirstRegion); offset += RecordSize) {
        const Int flags = U64(data, offset);
        const Int segment = U64(data, offset + 8);
        const Int size = U64(data, offset + 16);
        const Int sizeAgain = U64(data, offset + 24);
        if (size == 0 || size != sizeAgain) break;
        if (segment >= length || segment < 0x350 || segment % 0x10 != 0) break;
        if (size > length) break;
        records.push_back({flags, segment, size});
    }
    return records;
}

struct Elf {
    std::size_t inner = 0;
    std::vector<std::uint8_t> header;
    std::vector<Header> headers;
};

Elf ParseElfAt(Bytes data, std::size_t inner) {
    const Int length = static_cast<Int>(data.size());
    if (static_cast<Int>(inner) + 0x40 > length) Refuse("inner ELF header is truncated");
    Elf elf;
    elf.inner = inner;
    elf.header.assign(data.begin() + static_cast<std::ptrdiff_t>(inner), data.begin() + static_cast<std::ptrdiff_t>(inner + 0x40));
    const Bytes header(elf.header);
    if (header[4] != 2 || header[5] != 1) Refuse("inner ELF is not 64-bit little-endian");
    const auto version = U32(header, 0x14);
    if (header[6] != 1 || version != 1)
        Refuse("unsupported inner ELF version (identification " + Decimal(header[6]) + ", object " + Decimal(version) + ")");
    const Int programOffset = U64(header, 0x20);
    const auto machine = U16(header, 0x12);
    if (machine != 62) Refuse("unsupported inner ELF machine " + Decimal(machine) + " (expected 62)");
    const auto headerSize = U16(header, 0x34);
    if (headerSize != 64) Refuse("invalid inner ELF header size " + Decimal(headerSize) + " (expected 64)");
    const Int entrySize = U16(header, 0x36);
    const Int count = U16(header, 0x38);
    if (entrySize != 56 || count == 0) Refuse("program header table is " + Decimal(count) + " entries of " + Decimal(entrySize) + " bytes");
    if (programOffset < 0x40) Refuse("ELF program header table overlaps the ELF header");
    if (static_cast<Int>(inner) + programOffset + count * entrySize > length) Refuse("ELF program header table does not fit the file");
    for (Int index = 0; index < count; ++index) {
        const auto offset = static_cast<std::size_t>(static_cast<Int>(inner) + programOffset + index * 56);
        Header item;
        item.index = index;
        item.type = U32(data, offset);
        item.flags = U32(data, offset + 4);
        item.offset = U64(data, offset + 8);
        item.vaddr = U64(data, offset + 16);
        item.size = U64(data, offset + 32);
        item.memory = U64(data, offset + 40);
        item.align = U64(data, offset + 48);
        item.source = item.offset;
        const auto label = "segment " + Decimal(index);
        if (item.type != PtNull && item.align && (item.align & (item.align - 1))) Refuse(label + " alignment is not a power of two");
        if ((item.type == PtLoad || item.type == PtTls) && item.size > item.memory) Refuse(label + " file size exceeds memory size");
        if (item.type == PtTls) {
            if (item.align > 8192) Refuse(label + " TLS alignment exceeds 8192");
            if (item.memory > 0x7FFF0000) Refuse(label + " TLS memory size exceeds 0x7fff0000");
        }
        if ((item.type == PtLoad || item.type == PtTls) && item.memory > (static_cast<Int>(1) << 64) - item.vaddr)
            Refuse(label + " memory range exceeds ELF64");
        elf.headers.push_back(item);
    }
    return elf;
}

std::optional<std::size_t> Find(Bytes data, std::size_t start) {
    static constexpr std::uint8_t Magic[] = {0x7f, 'E', 'L', 'F'};
    if (start > data.size()) return std::nullopt;
    const auto found = std::search(data.begin() + static_cast<std::ptrdiff_t>(start), data.end(), std::begin(Magic), std::end(Magic));
    if (found == data.end()) return std::nullopt;
    return static_cast<std::size_t>(found - data.begin());
}

Elf ParseElf(Bytes data) {
    auto inner = Find(data, 0);
    if (!inner) Refuse("no inner ELF header");
    std::optional<SelfRefused> first;
    while (inner) {
        try {
            return ParseElfAt(data, *inner);
        } catch (const SelfRefused& error) {
            if (!first) first = error;
        }
        inner = Find(data, *inner + 1);
    }
    throw *first;
}

std::vector<std::uint8_t> PlaceSegments(Bytes data, std::vector<Header>& headers, const std::vector<Record>& records) {
    const Int length = static_cast<Int>(data.size());
    for (auto& header : headers)
        if (header.type == PtNull) header.flags = header.offset = header.vaddr = header.size = header.memory = header.align = header.source = 0;
    std::vector<int> loads;
    for (std::size_t index = 0; index < headers.size(); ++index)
        if (headers[index].type == PtLoad) loads.push_back(static_cast<int>(index));
    std::vector<std::uint8_t> zeroFilled;
    std::vector<bool> used(records.size(), false);
    std::vector<bool> placed(headers.size(), false);
    for (const auto& record : records) {
        const Int target = record.flags >> RecordSegmentShift;
        if ((record.flags & RecordHasSegment) && target < static_cast<Int>(headers.size()) && !placed[static_cast<std::size_t>(target)] &&
            headers[static_cast<std::size_t>(target)].size == record.size) {
            headers[static_cast<std::size_t>(target)].source = record.segment;
            placed[static_cast<std::size_t>(target)] = true;
        }
    }
    std::vector<int> recorded;
    for (std::size_t index = 0; index < headers.size(); ++index)
        if (placed[index] && headers[index].vaddr == 0 && headers[index].type != PtLoad) recorded.push_back(static_cast<int>(index));
    const auto smallest = [&](const std::vector<int>& candidates) {
        int best = candidates.front();
        for (const auto candidate : candidates)
            if (headers[static_cast<std::size_t>(candidate)].size < headers[static_cast<std::size_t>(best)].size) best = candidate;
        return best;
    };
    for (std::size_t index = 0; index < headers.size(); ++index) {
        auto& header = headers[index];
        if (header.type != PtInterp || header.vaddr != 0 || !header.size || placed[index]) continue;
        std::vector<int> containers;
        for (const auto load : loads) {
            const auto& candidate = headers[static_cast<std::size_t>(load)];
            if (candidate.offset <= header.offset && header.offset + header.size <= candidate.offset + candidate.size) containers.push_back(load);
        }
        if (!containers.empty()) {
            header.host = smallest(containers);
            placed[index] = true;
        }
    }
    for (std::size_t index = 0; index < headers.size(); ++index) {
        auto& header = headers[index];
        if (header.type != PtDynamic || header.vaddr != 0 || !header.size || placed[index]) continue;
        std::vector<int> containers;
        for (const auto other : recorded) {
            const auto& candidate = headers[static_cast<std::size_t>(other)];
            if (candidate.offset <= header.offset && header.offset + header.size <= candidate.offset + candidate.size) containers.push_back(other);
        }
        if (!containers.empty()) {
            const auto container = smallest(containers);
            const auto& chosen = headers[static_cast<std::size_t>(container)];
            header.source = chosen.source + header.offset - chosen.offset;
            header.container = container;
            placed[index] = true;
        }
    }
    if (!recorded.empty()) {
        int last = recorded.front();
        for (const auto candidate : recorded)
            if (headers[static_cast<std::size_t>(candidate)].offset > headers[static_cast<std::size_t>(last)].offset) last = candidate;
        const auto& lastHeader = headers[static_cast<std::size_t>(last)];
        Int cursor = lastHeader.source + lastHeader.size;
        const Int lastOffset = lastHeader.offset;
        std::vector<int> trailing;
        for (std::size_t index = 0; index < headers.size(); ++index) {
            const auto& header = headers[index];
            if (!placed[index] && header.vaddr == 0 && header.type != PtLoad && header.size && header.offset > lastOffset)
                trailing.push_back(static_cast<int>(index));
        }
        std::stable_sort(trailing.begin(), trailing.end(), [&](int left, int right) {
            return headers[static_cast<std::size_t>(left)].offset < headers[static_cast<std::size_t>(right)].offset;
        });
        for (const auto index : trailing) {
            auto& header = headers[static_cast<std::size_t>(index)];
            placed[static_cast<std::size_t>(index)] = true;
            if (header.type == PtNote) {
                header.source = 0;
                header.size = 0;
                continue;
            }
            header.source = cursor;
            cursor += header.size;
            if (cursor > length) {
                if (header.type != PtSceVersion) Refuse("segment " + Decimal(header.index) + " does not fit the file");
                header.source = 0;
                header.size = 0;
            }
        }
    }
    for (const auto load : loads) {
        auto& header = headers[static_cast<std::size_t>(load)];
        if (header.size == 0 || placed[static_cast<std::size_t>(load)]) continue;
        for (std::size_t index = 0; index < records.size(); ++index) {
            if ((records[index].flags & RecordHasSegment) || used[index]) continue;
            if (records[index].size == header.size) {
                used[index] = true;
                header.source = records[index].segment;
                break;
            }
        }
    }
    for (const auto load : loads) {
        const auto& header = headers[static_cast<std::size_t>(load)];
        if (header.size && (header.source < 0 || header.source > length || header.size > length - header.source))
            Refuse("segment " + Decimal(header.index) + " does not fit the file");
    }
    const auto loadFor = [&](Int vaddr, Int size) {
        int found = -1;
        for (const auto load : loads) {
            const auto& header = headers[static_cast<std::size_t>(load)];
            const Int end = header.vaddr + header.memory;
            if (header.memory && header.vaddr <= vaddr && (vaddr < end || (size == 0 && vaddr == end))) found = load;
        }
        return found;
    };
    std::optional<std::pair<Int, Int>> tail;
    for (std::size_t index = 0; index < headers.size(); ++index) {
        auto& header = headers[index];
        if (header.type == PtLoad) continue;
        if (header.host >= 0) {
            const auto& host = headers[static_cast<std::size_t>(header.host)];
            header.source = host.source + header.offset - host.offset;
        }
        if (placed[index]) {
            const auto host = loadFor(header.vaddr, header.size);
            if (host >= 0) {
                const auto& hostHeader = headers[static_cast<std::size_t>(host)];
                const Int offset = header.vaddr - hostHeader.vaddr;
                if (hostHeader.size && offset <= hostHeader.size && header.size <= hostHeader.size - offset &&
                    header.source == hostHeader.source + offset)
                    header.host = host;
            }
            if (header.size && (!tail || header.offset > tail->first)) tail = std::pair(header.offset, header.source - header.offset);
            continue;
        }
        if (header.vaddr != 0 || header.type == PtPhdr || header.type == PtDynamic || header.type == PtTls) {
            const auto host = loadFor(header.vaddr, header.size);
            if (host < 0) {
                if (header.size == 0) {
                    header.source = 0;
                    continue;
                }
                Refuse("segment " + Decimal(header.index) + " vaddr " + Hex(header.vaddr) + " is in no PT_LOAD");
            }
            const auto& hostHeader = headers[static_cast<std::size_t>(host)];
            const Int offset = header.vaddr - hostHeader.vaddr;
            if (header.size && (offset > hostHeader.size || header.size > hostHeader.size - offset)) {
                if (header.type != PtTls || header.size > hostHeader.memory - offset)
                    Refuse("segment " + Decimal(header.index) + " does not fit the file-backed range of PT_LOAD " + Decimal(hostHeader.index));
                const Int limit = std::max(MaxOutputFactor * length, MinOutputLimit);
                if (static_cast<Int>(zeroFilled.size()) + header.size > limit)
                    Refuse("segment " + Decimal(header.index) + " needs " + Decimal(header.size) + " bytes of output, more than the " +
                           Decimal(limit) + " allowed for a " + Decimal(length) + " byte container");
                std::vector<std::uint8_t> backed;
                if (offset < hostHeader.size) {
                    const Int begin = std::min(hostHeader.source + offset, length);
                    const Int end = std::min(hostHeader.source + hostHeader.size, length);
                    if (begin < end) backed.assign(data.begin() + static_cast<std::ptrdiff_t>(begin), data.begin() + static_cast<std::ptrdiff_t>(end));
                }
                header.source = length + static_cast<Int>(zeroFilled.size());
                zeroFilled.insert(zeroFilled.end(), backed.begin(), backed.end());
                zeroFilled.resize(zeroFilled.size() + static_cast<std::size_t>(header.size - static_cast<Int>(backed.size())), 0);
                continue;
            }
            if (hostHeader.size == 0 || offset > hostHeader.size) {
                header.source = 0;
                continue;
            }
            header.host = host;
            header.source = hostHeader.source + offset;
            if (!tail || header.offset > tail->first) tail = std::pair(header.offset, header.source - header.offset);
        } else if (header.size) {
            header.source = header.offset + (tail ? tail->second : 0);
            if (header.source > length) header.source = length;
            const Int keep = std::max<Int>(0, length - header.source);
            if (header.size > keep && header.type != PtSceVersion && header.type != PtNote)
                Refuse("segment " + Decimal(header.index) + " does not fit the file");
            header.size = std::min(header.size, keep);
            header.memory = std::min(header.memory, keep);
        }
    }
    const Int end = length + static_cast<Int>(zeroFilled.size());
    for (const auto& header : headers) {
        if (header.type == PtLoad && header.size == 0) continue;
        if (header.source < 0 || header.source > end || header.size > end - header.source)
            Refuse("segment " + Decimal(header.index) + " does not fit the file");
    }
    return zeroFilled;
}

double Entropy(Bytes data, Int start, Int size) {
    const Int length = static_cast<Int>(data.size());
    const Int begin = std::min(std::max<Int>(start, 0), length);
    const Int finish = std::min(std::max<Int>(start + size, begin), length);
    const auto count = static_cast<std::size_t>(finish - begin);
    if (count == 0) return 0.0;
    std::size_t counts[256] = {};
    std::vector<std::uint8_t> order;
    for (std::size_t index = 0; index < count; ++index) {
        const auto byte = data[static_cast<std::size_t>(begin) + index];
        if (counts[byte]++ == 0) order.push_back(byte);
    }
    double sum = 0;
    const auto total = static_cast<double>(count);
    for (const auto byte : order) {
        const double share = static_cast<double>(counts[byte]) / total;
        sum += share * std::log2(share);
    }
    return -sum;
}

double SegmentEntropy(Bytes data, const Header& header) {
    if (header.size <= EntropySample) return Entropy(data, header.source, header.size);
    const Int offsets[] = {0, (header.size - EntropySample) / 2, header.size - EntropySample};
    double lowest = 0;
    bool first = true;
    for (const auto offset : offsets) {
        const auto value = Entropy(data, header.source + offset, EntropySample);
        if (first || value < lowest) lowest = value;
        first = false;
    }
    return lowest;
}

std::string Fixed2(double value) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.2f", value);
    return buffer;
}

void CheckDecrypted(Bytes data, const std::vector<Header>& headers) {
    std::vector<std::tuple<Int, Int, double>> encrypted;
    Int encryptedLarge = 0;
    bool encryptedCode = false;
    Int total = 0;
    std::size_t loads = 0;
    for (const auto& header : headers) {
        if (header.type != PtLoad || header.size == 0) continue;
        ++loads;
        total += header.size;
        const auto value = SegmentEntropy(data, header);
        if (value >= EntropyLimit) {
            encrypted.emplace_back(header.index, header.source, value);
            encryptedCode = encryptedCode || (header.flags & PfX);
            if (header.size >= EntropyLarge) encryptedLarge += header.size;
        }
    }
    const bool every = encrypted.size() == loads;
    if (!encrypted.empty() && (every || (encryptedCode && encryptedLarge * 2 > total))) {
        std::string listed;
        for (std::size_t index = 0; index < encrypted.size(); ++index) {
            const auto& [segment, source, value] = encrypted[index];
            listed += (index ? ", " : "") + std::string("segment ") + Decimal(segment) + " at " + Hex(source) + " (" + Fixed2(value) + " bits per byte)";
        }
        if (every) Refuse("every load segment looks encrypted: " + listed);
        Refuse("most load bytes look encrypted: " + listed);
    }
}

std::string_view PhdrName(Int type) {
    switch (static_cast<long long>(type)) {
    case 1: return "PT_LOAD";
    case 2: return "PT_DYNAMIC";
    case 3: return "PT_INTERP";
    case 4: return "PT_NOTE";
    case 6: return "PT_PHDR";
    case 7: return "PT_TLS";
    case 0x6474E550: return "PT_GNU_EH_FRAME";
    case 0x6474E551: return "PT_GNU_STACK";
    case 0x6474E552: return "PT_GNU_RELRO";
    case 0x61000000: return "PT_SCE_DYNLIBDATA";
    case 0x61000001: return "PT_OS_PROCPARAM";
    case 0x61000002: return "PT_OS_0x61000002";
    case 0x6FFFFF00: return "PT_OS_0x6fffff00";
    case 0x6FFFFF01: return "PT_OS_0x6fffff01";
    default: return {};
    }
}

}

std::vector<std::uint8_t> UnwrapSelf(std::span<const std::uint8_t> data, const std::string& name, std::string* verbose) {
    const Int length = static_cast<Int>(data.size());
    if (length < FirstRegion) Refuse("file is smaller than the SELF header area");
    const Int magic = U32(data, 0);
    if (magic != SelfMagic && magic != SelfMagicKernel) Refuse("not a SELF container (magic " + Hex(magic) + ")");
    const auto records = ReadRecords(data);
    auto elf = ParseElf(data);
    auto& headers = elf.headers;
    int phdr = -1;
    for (std::size_t index = 0; index < headers.size(); ++index) {
        if (headers[index].type != PtPhdr) continue;
        if (phdr >= 0) Refuse("more than one PT_PHDR segment");
        phdr = static_cast<int>(index);
    }
    const Int tableSize = static_cast<Int>(headers.size()) * 56;
    if (phdr >= 0) {
        const auto& item = headers[static_cast<std::size_t>(phdr)];
        if (item.size < tableSize || item.memory < tableSize) Refuse("PT_PHDR does not cover the program header table");
        for (const auto& header : headers)
            if (header.type == PtLoad && header.index < item.index) Refuse("PT_PHDR must precede the load segments");
    }
    const auto zeroFilled = PlaceSegments(data, headers, records);
    if (phdr >= 0) {
        const auto& item = headers[static_cast<std::size_t>(phdr)];
        if (item.host < 0) Refuse("PT_PHDR is not in a file-backed load segment");
        const Int table = static_cast<Int>(elf.inner) + static_cast<Int>(U64(elf.header, 0x20));
        const auto slice = [&](Int start) {
            const Int begin = std::min(std::max<Int>(start, 0), length);
            const Int end = std::min(std::max<Int>(start + tableSize, begin), length);
            return std::vector<std::uint8_t>(data.begin() + static_cast<std::ptrdiff_t>(begin), data.begin() + static_cast<std::ptrdiff_t>(end));
        };
        if (slice(item.source) != slice(table)) Refuse("PT_PHDR does not map the program header table");
    }
    CheckDecrypted(data, headers);

    std::vector<std::unique_ptr<Region>> storage;
    std::vector<Region*> regions;
    std::vector<Region*> loadRegions(headers.size(), nullptr);
    for (std::size_t index = 0; index < headers.size(); ++index) {
        const auto& header = headers[index];
        if (header.type == PtLoad && header.size) {
            storage.push_back(std::make_unique<Region>(Region{header.source, header.size, header.vaddr, header.align, 0}));
            regions.push_back(storage.back().get());
            loadRegions[index] = storage.back().get();
        }
    }
    const auto regionFor = [&](Int offset, Int size) -> Region* {
        for (auto* region : regions)
            if (region->old <= offset && offset + size <= region->old + region->size) return region;
        return nullptr;
    };
    for (const auto& header : headers) {
        if (header.type == PtLoad || header.size == 0 || header.container >= 0) continue;
        if (!regionFor(header.source, header.size)) {
            storage.push_back(std::make_unique<Region>(Region{header.source, header.size, header.vaddr, header.align, 0}));
            regions.push_back(storage.back().get());
        }
    }
    std::stable_sort(regions.begin(), regions.end(), [](const Region* left, const Region* right) { return left->old < right->old; });
    const auto outputRegion = [&](const Header& header) -> Region* {
        const int host = header.type == PtLoad ? static_cast<int>(header.index) : header.host;
        Region* region = host >= 0 ? loadRegions[static_cast<std::size_t>(host)] : nullptr;
        return region ? region : regionFor(header.source, header.size);
    };
    for (const auto& header : headers) {
        if (header.size == 0 && (header.type == PtLoad || header.source == 0)) continue;
        auto* region = outputRegion(header);
        const Int alignment = header.align;
        if (!region || alignment <= 1 || (alignment & (alignment - 1))) continue;
        Int current = region->align;
        current = PowerOfTwo(current) ? current : 1;
        const Int address = header.vaddr - (header.source - region->old);
        if (PyMod(address - region->vaddr, std::min(current, alignment)))
            Refuse("segment " + Decimal(header.index) + " has incompatible alignment within its output region");
        if (alignment > current) {
            region->align = alignment;
            region->vaddr = address;
        }
    }
    Int programOffset = U64(elf.header, 0x20);
    Int cursor = std::max(FirstRegion, programOffset + tableSize);
    Int padding = 0;
    for (auto* region : regions) {
        const Int alignment = PowerOfTwo(region->align) ? region->align : 1;
        const Int placedAt = cursor + PyMod(region->vaddr - cursor, alignment);
        padding += placedAt - cursor;
        region->newOffset = placedAt;
        cursor = placedAt + region->size;
    }
    Int emptyEnd = cursor;
    for (const auto& header : headers)
        if (header.type == PtLoad && header.size == 0) emptyEnd = std::max(emptyEnd, PyMod(header.vaddr, std::max<Int>(header.align, 1)));
    padding += emptyEnd - cursor;
    if (padding > MaxAlignmentPadding)
        Refuse("segment alignment requires more than " + Decimal(MaxAlignmentPadding) + " bytes of output padding");
    cursor = emptyEnd;
    const Int outputLimit = std::max(MaxOutputFactor * length, MinOutputLimit);
    if (cursor > outputLimit)
        Refuse("the load segments need " + Decimal(cursor) + " bytes of output, more than the " + Decimal(outputLimit) + " allowed for a " +
               Decimal(length) + " byte container");

    std::vector<std::uint8_t> result(static_cast<std::size_t>(cursor), 0);
    for (const auto* region : regions) {
        const Int start = region->old;
        const Int end = start + region->size;
        const Int filePartEnd = std::min(end, length);
        const Int filePart = std::max<Int>(0, filePartEnd - std::min(start, length));
        const auto target = static_cast<std::size_t>(region->newOffset);
        if (filePart) std::copy_n(data.begin() + static_cast<std::ptrdiff_t>(start), static_cast<std::size_t>(filePart), result.begin() + static_cast<std::ptrdiff_t>(target));
        if (filePart < region->size) {
            const Int tailStart = std::max<Int>(0, start - length);
            const Int tailEnd = end - length;
            const auto count = static_cast<std::size_t>(tailEnd - tailStart);
            if (static_cast<Int>(count) != region->size - filePart || tailEnd > static_cast<Int>(zeroFilled.size()))
                Refuse("segment data does not fit its output region");
            std::copy_n(zeroFilled.begin() + static_cast<std::ptrdiff_t>(tailStart), count,
                        result.begin() + static_cast<std::ptrdiff_t>(target + static_cast<std::size_t>(filePart)));
        }
    }
    for (auto& header : headers) {
        if (header.size == 0 && (header.type == PtLoad || header.source == 0)) {
            header.newOffset = header.type == PtLoad ? PyMod(header.vaddr, std::max<Int>(header.align, 1)) : 0;
            continue;
        }
        const auto* region = outputRegion(header);
        header.newOffset = region ? region->newOffset + (header.source - region->old) : header.source;
        if (header.newOffset + header.size > static_cast<Int>(result.size())) Refuse("segment " + Decimal(header.index) + " escaped the output");
    }
    if (phdr >= 0) {
        programOffset = headers[static_cast<std::size_t>(phdr)].newOffset;
        Put(elf.header, 0x20, Unsigned(programOffset), 8);
    }
    std::copy(elf.header.begin(), elf.header.end(), result.begin());
    Put(result, 0x28, 0, 8);
    Put(result, 0x3C, 0, 2);
    Put(result, 0x3E, 0, 2);
    for (const auto& item : headers) {
        const auto offset = static_cast<std::size_t>(Unsigned(programOffset + item.index * 56));
        Put(result, offset, Unsigned(item.type), 4);
        Put(result, offset + 4, Unsigned(item.flags), 4);
        Put(result, offset + 8, Unsigned(item.newOffset), 8);
        Put(result, offset + 16, Unsigned(item.vaddr), 8);
        Put(result, offset + 24, Unsigned(item.vaddr), 8);
        Put(result, offset + 32, Unsigned(item.size), 8);
        Put(result, offset + 40, Unsigned(item.memory), 8);
        Put(result, offset + 48, Unsigned(item.align), 8);
    }
    if (verbose) {
        *verbose += name + ": " + Hex(length) + " bytes, inner ELF at " + Hex(static_cast<Int>(elf.inner)) + ", " + Decimal(static_cast<Int>(headers.size())) +
                    " program headers, " + Decimal(static_cast<Int>(records.size())) + " SELF records\n";
        for (const auto& item : headers) {
            auto label = std::string(PhdrName(item.type));
            if (label.empty()) label = "PT_" + Hex(item.type);
            const auto moved = item.newOffset == item.offset ? std::string() : ", was " + Hex(item.offset);
            *verbose += "  [" + Padded(Decimal(item.index), 2, false) + "] " + Padded(label, 18, true) + " vaddr=" + Hex(item.vaddr, 11) +
                        " filesz=" + Hex(item.size, 10) + " offset=" + Hex(item.newOffset, 10) + moved + "\n";
        }
    }
    return result;
}

}
