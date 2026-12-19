#include "GuestImage.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>

namespace rx {
namespace {

constexpr std::uint64_t InlineDataBytes = 256;
constexpr std::uint64_t ZeroRunBytes = 16384;
constexpr std::uint32_t ProgramLoad = 1;
constexpr std::uint32_t ProgramDynamic = 2;
constexpr std::uint32_t ProgramTls = 7;
constexpr std::uint32_t ProgramProcessParameters = 0x61000001;
constexpr std::int64_t TagNull = 0;
constexpr std::int64_t TagPltRelocationSize = 2;
constexpr std::int64_t TagStringTable = 5;
constexpr std::int64_t TagSymbolTable = 6;
constexpr std::int64_t TagRela = 7;
constexpr std::int64_t TagRelaSize = 8;
constexpr std::int64_t TagRelaEntry = 9;
constexpr std::int64_t TagSymbolEntry = 11;
constexpr std::int64_t TagPltRelocationType = 20;
constexpr std::int64_t TagJumpRelocations = 23;
constexpr std::uint32_t RelocationNone = 0;
constexpr std::uint32_t Relocation64 = 1;
constexpr std::uint32_t RelocationCopy = 5;
constexpr std::uint32_t RelocationGlobalData = 6;
constexpr std::uint32_t RelocationJumpSlot = 7;
constexpr std::uint32_t RelocationRelative = 8;
constexpr std::uint8_t BindingWeak = 2;
constexpr std::uint8_t TypeTls = 6;
constexpr std::uint64_t PageAlignment = 0x4000;

struct ProgramHeader {
    std::uint32_t type;
    std::uint32_t flags;
    std::uint64_t offset;
    std::uint64_t address;
    std::uint64_t physical;
    std::uint64_t fileSize;
    std::uint64_t memorySize;
    std::uint64_t alignment;
};

struct Symbol {
    std::uint32_t name;
    std::uint8_t info;
    std::uint8_t other;
    std::uint16_t section;
    std::uint64_t value;
    std::uint64_t size;
};

struct Rela {
    std::uint64_t offset;
    std::uint64_t info;
    std::int64_t addend;
};

class ElfFile {
public:
    explicit ElfFile(const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        if (!stream) throw std::runtime_error("cannot open " + path.string());
        bytes_.assign(std::istreambuf_iterator<char>(stream), {});
        if (bytes_.size() < 64 || std::memcmp(bytes_.data(), "\x7f" "ELF", 4) != 0 || bytes_[4] != 2 || bytes_[5] != 1)
            throw std::runtime_error(path.string() + " is not a little-endian 64-bit ELF file");
        if (Read<std::uint16_t>(18) != 62) throw std::runtime_error(path.string() + " is not an x86-64 ELF file");
        entry_ = Read<std::uint64_t>(24);
        const auto programOffset = Read<std::uint64_t>(32);
        const auto programSize = Read<std::uint16_t>(54);
        const auto programCount = Read<std::uint16_t>(56);
        for (std::uint16_t index = 0; index < programCount; ++index) programs_.push_back(Read<ProgramHeader>(programOffset + std::uint64_t{index} * programSize));
    }

    template <typename T>
    T Read(std::uint64_t offset) const {
        if (offset > bytes_.size() || sizeof(T) > bytes_.size() - offset) throw std::runtime_error("the ELF file is truncated");
        T value;
        std::memcpy(&value, bytes_.data() + offset, sizeof(value));
        return value;
    }

    std::uint64_t FileOffset(std::uint64_t address, std::uint64_t size) const {
        for (const auto& program : programs_) {
            if (program.type != ProgramLoad) continue;
            if (address >= program.address && address - program.address <= program.fileSize && size <= program.fileSize - (address - program.address))
                return program.offset + (address - program.address);
        }
        throw std::runtime_error(std::format("address {:#x} is not in the file", address));
    }

    std::string String(std::uint64_t table, std::uint32_t index) const {
        std::uint64_t offset = FileOffset(table + index, 1);
        std::string text;
        while (offset < bytes_.size() && bytes_[offset] != 0) text.push_back(static_cast<char>(bytes_[offset++]));
        return text;
    }

    const std::vector<std::uint8_t>& Bytes() const { return bytes_; }
    const std::vector<ProgramHeader>& Programs() const { return programs_; }
    std::uint64_t Entry() const { return entry_; }

private:
    std::vector<std::uint8_t> bytes_;
    std::vector<ProgramHeader> programs_;
    std::uint64_t entry_ = 0;
};

std::string Quoted(const std::string& name, ObjectFormat format) {
    return "\"" + std::string(format == ObjectFormat::MachO ? "_" : "") + name + "\"";
}

std::string Signed(std::int64_t value) {
    if (value == 0) return "";
    if (value < 0) return std::format("-{:#x}", static_cast<std::uint64_t>(0) - static_cast<std::uint64_t>(value));
    return std::format("+{:#x}", value);
}

}

GuestImageLayout ReadGuestImage(const std::filesystem::path& input) {
    const ElfFile file(input);
    GuestImageLayout layout;
    std::uint64_t low = UINT64_MAX;
    std::uint64_t high = 0;
    std::optional<std::uint64_t> dynamic;
    for (const auto& program : file.Programs()) {
        if (program.type == ProgramDynamic) dynamic = program.offset;
        if (program.type == ProgramTls) layout.tls = ImageTls{program.address, program.fileSize, program.memorySize, program.alignment};
        if (program.type == ProgramProcessParameters) {
            if (layout.processParameters) throw std::runtime_error(input.string() + " has more than one process parameter segment");
            layout.processParameters = std::pair{program.address, program.fileSize};
        }
        if (program.type != ProgramLoad || program.memorySize == 0) continue;
        low = std::min(low, program.address);
        high = std::max(high, program.address + program.memorySize);
    }
    if (low == UINT64_MAX) throw std::runtime_error(input.string() + " has no load segments");
    layout.low = low / PageAlignment * PageAlignment;
    layout.entry = file.Entry();
    layout.bytes.assign(high - layout.low, 0);
    for (const auto& program : file.Programs()) {
        if (program.type != ProgramLoad || program.fileSize == 0) continue;
        if (program.offset > file.Bytes().size() || program.fileSize > file.Bytes().size() - program.offset) throw std::runtime_error("a load segment runs past the end of the file");
        std::memcpy(layout.bytes.data() + (program.address - layout.low), file.Bytes().data() + program.offset, program.fileSize);
    }
    if (!dynamic) return layout;

    std::map<std::int64_t, std::uint64_t> tags;
    for (std::uint64_t offset = *dynamic;; offset += 16) {
        const auto tag = file.Read<std::int64_t>(offset);
        if (tag == TagNull) break;
        tags[tag] = file.Read<std::uint64_t>(offset + 8);
    }
    if (tags.contains(TagRelaEntry) && tags[TagRelaEntry] != sizeof(Rela)) throw std::runtime_error("unexpected RELA entry size");
    if (tags.contains(TagSymbolEntry) && tags[TagSymbolEntry] != sizeof(Symbol)) throw std::runtime_error("unexpected symbol entry size");
    if (tags.contains(TagPltRelocationType) && tags[TagPltRelocationType] != TagRela) throw std::runtime_error("PLT relocations are not RELA");

    const auto relocate = [&](std::uint64_t address, std::uint64_t bytes) {
        if (bytes == 0) return;
        const auto start = file.FileOffset(address, bytes);
        for (std::uint64_t index = 0; index < bytes / sizeof(Rela); ++index) {
            const auto rela = file.Read<Rela>(start + index * sizeof(Rela));
            const auto type = static_cast<std::uint32_t>(rela.info);
            const auto symbolIndex = static_cast<std::uint32_t>(rela.info >> 32);
            if (type == RelocationNone) continue;
            if (rela.offset < layout.low || rela.offset - layout.low + 8 > layout.bytes.size())
                throw std::runtime_error(std::format("relocation at {:#x} is outside the image", rela.offset));
            ImageFixup fixup;
            fixup.offset = rela.offset - layout.low;
            if (type == RelocationRelative) {
                fixup.kind = FixupKind::Image;
                fixup.addend = rela.addend - static_cast<std::int64_t>(layout.low);
            } else if (type == Relocation64 || type == RelocationGlobalData || type == RelocationJumpSlot) {
                if (!tags.contains(TagSymbolTable) || !tags.contains(TagStringTable)) throw std::runtime_error("a symbol relocation without a symbol table");
                const auto symbol = file.Read<Symbol>(file.FileOffset(tags[TagSymbolTable] + std::uint64_t{symbolIndex} * sizeof(Symbol), sizeof(Symbol)));
                if ((symbol.info & 0x0F) == TypeTls) throw std::runtime_error(std::format("relocation at {:#x} names a TLS symbol", rela.offset));
                const std::int64_t addend = type == Relocation64 ? rela.addend : 0;
                if (symbol.section != 0) {
                    fixup.kind = FixupKind::Image;
                    fixup.addend = static_cast<std::int64_t>(symbol.value - layout.low) + addend;
                } else {
                    fixup.kind = FixupKind::Symbol;
                    fixup.symbol = file.String(tags[TagStringTable], symbol.name);
                    fixup.addend = addend;
                    fixup.weak = (symbol.info >> 4) == BindingWeak;
                }
            } else if (type == RelocationCopy) {
                throw std::runtime_error(std::format("copy relocation at {:#x} is not supported", rela.offset));
            } else {
                throw std::runtime_error(std::format("relocation type {} at {:#x} is not supported", type, rela.offset));
            }
            layout.fixups.push_back(fixup);
        }
    };
    if (tags.contains(TagRela)) relocate(tags[TagRela], tags.contains(TagRelaSize) ? tags[TagRelaSize] : 0);
    if (tags.contains(TagJumpRelocations)) relocate(tags[TagJumpRelocations], tags.contains(TagPltRelocationSize) ? tags[TagPltRelocationSize] : 0);
    std::sort(layout.fixups.begin(), layout.fixups.end(), [](const ImageFixup& left, const ImageFixup& right) { return left.offset < right.offset; });
    for (std::size_t index = 1; index < layout.fixups.size(); ++index) {
        if (layout.fixups[index].offset < layout.fixups[index - 1].offset + 8)
            throw std::runtime_error(std::format("relocations at image offsets {:#x} and {:#x} overlap", layout.fixups[index - 1].offset, layout.fixups[index].offset));
    }
    for (const auto& fixup : layout.fixups) std::memset(layout.bytes.data() + fixup.offset, 0, 8);
    return layout;
}

JumpImports FindJumpImports(const GuestImageLayout& layout) {
    static const std::map<std::string, JumpImport> names{
        {"gNQ1V2vfXDE", JumpImport::SetJump}, {"sjpkrhugvVI", JumpImport::SetJump}, {"aRo9AhFUXcM", JumpImport::SetJump},
        {"lKEN2IebgJ0", JumpImport::LongJump}, {"+F+9hhi6k9Q", JumpImport::LongJump}, {"pebqbE5ws8s", JumpImport::LongJump},
        {"setjmp", JumpImport::SetJump}, {"_setjmp", JumpImport::SetJump}, {"sigsetjmp", JumpImport::SetJump}, {"__sigsetjmp", JumpImport::SetJump},
        {"longjmp", JumpImport::LongJump}, {"_longjmp", JumpImport::LongJump}, {"siglongjmp", JumpImport::LongJump}, {"__longjmp_chk", JumpImport::LongJump},
    };
    JumpImports jumps;
    for (const auto& fixup : layout.fixups) {
        if (fixup.kind != FixupKind::Symbol || fixup.addend != 0) continue;
        const auto name = fixup.symbol.substr(0, fixup.symbol.find('#'));
        if (const auto found = names.find(name); found != names.end()) jumps[layout.low + fixup.offset] = found->second;
    }
    return jumps;
}

void WriteGuestImage(const GuestImageLayout& layout, const std::filesystem::path& directory, ObjectFormat format, std::uint64_t entry) {
    std::filesystem::create_directories(directory);
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        const auto name = entry.path().filename().string();
        if (name == "Image.bin" || (name.starts_with("Image.") && name.ends_with(".bin"))) std::filesystem::remove(entry.path());
    }

    const bool macho = format == ObjectFormat::MachO;
    const std::string image = macho ? "_rx_guest_image" : "rx_guest_image";
    std::string assembly;
    if (macho) {
        assembly += "    .section __DATA,__rx_image\n    .p2align 14\n";
        assembly += "    .globl " + image + "\n    .private_extern " + image + "\n";
    } else {
        assembly += "    .section .data.rx_guest_image,\"aw\",@progbits\n    .balign 16384\n";
        assembly += "    .globl " + image + "\n    .hidden " + image + "\n    .type " + image + ",@object\n";
    }
    std::map<std::string, bool> symbols;
    for (const auto& fixup : layout.fixups) {
        if (fixup.kind == FixupKind::Symbol) symbols[fixup.symbol] = symbols.contains(fixup.symbol) ? (symbols[fixup.symbol] && fixup.weak) : fixup.weak;
    }
    for (const auto& [name, weak] : symbols) {
        if (weak) assembly += std::string(macho ? "    .weak_reference " : "    .weak ") + Quoted(name, format) + "\n";
    }
    assembly += image + ":\n";
    std::uint64_t position = 0;
    std::size_t chunks = 0;
    const auto data = [&](std::uint64_t begin, std::uint64_t end) {
        if (end - begin <= InlineDataBytes) {
            for (std::uint64_t line = begin; line < end; line += 16) {
                assembly += "    .byte ";
                for (std::uint64_t index = line; index < std::min(end, line + 16); ++index)
                    assembly += std::format("{}{:#04x}", index == line ? "" : ",", layout.bytes[index]);
                assembly += "\n";
            }
            return;
        }
        const auto name = std::format("Image.{:05}.bin", chunks++);
        std::ofstream binary(directory / name, std::ios::binary);
        binary.write(reinterpret_cast<const char*>(layout.bytes.data() + begin), static_cast<std::streamsize>(end - begin));
        if (!binary) throw std::runtime_error("cannot write " + name);
        assembly += std::format("    .incbin \"{}\"\n", name);
    };
    const auto copy = [&](std::uint64_t end) {
        std::uint64_t start = position;
        std::uint64_t cursor = position;
        while (cursor < end) {
            if (layout.bytes[cursor] != 0) {
                ++cursor;
                continue;
            }
            std::uint64_t zeros = cursor;
            while (zeros < end && layout.bytes[zeros] == 0) ++zeros;
            if (zeros - cursor >= ZeroRunBytes) {
                if (cursor > start) data(start, cursor);
                assembly += std::format("    .zero {:#x}\n", zeros - cursor);
                start = zeros;
            }
            cursor = zeros;
        }
        if (end > start) data(start, end);
        position = end;
    };
    for (const auto& fixup : layout.fixups) {
        copy(fixup.offset);
        if (fixup.kind == FixupKind::Image) assembly += "    .quad " + image + Signed(fixup.addend) + "\n";
        else assembly += "    .quad " + Quoted(fixup.symbol, format) + Signed(fixup.addend) + "\n";
        position += 8;
    }
    copy(layout.bytes.size());
    if (!macho) assembly += std::format("    .size {}, {:#x}\n    .section .note.GNU-stack,\"\",@progbits\n", image, layout.bytes.size());
    {
        std::ofstream stream(directory / "Image.s", std::ios::binary);
        stream << assembly;
        if (!stream) throw std::runtime_error("cannot write Image.s");
    }

    const ImageTls tls = layout.tls.value_or(ImageTls{});
    std::string source;
    source += "#include \"rx/Runtime.hpp\"\n\n";
    source += "extern \"C\" unsigned char rx_guest_image[];\n\n";
    source += std::format("extern \"C\" const std::uint64_t rx_guest_image_low = {:#x}ull;\n", layout.low);
    source += std::format("extern \"C\" const std::uint64_t rx_guest_image_size = {:#x}ull;\n", layout.bytes.size());
    source += std::format("extern \"C\" const std::uint64_t rx_guest_entry = {:#x}ull;\n", entry);
    source += std::format("extern \"C\" const std::uint64_t rx_guest_tls_address = {:#x}ull;\n", tls.address);
    source += std::format("extern \"C\" const std::uint64_t rx_guest_tls_file_size = {:#x}ull;\n", tls.fileSize);
    source += std::format("extern \"C\" const std::uint64_t rx_guest_tls_memory_size = {:#x}ull;\n", tls.memorySize);
    source += std::format("extern \"C\" const std::uint64_t rx_guest_tls_alignment = {:#x}ull;\n\n", tls.alignment);
    source += std::format("static const bool rx_guest_image_placed = (rx_module_base = reinterpret_cast<std::uint64_t>(rx_guest_image) - {:#x}ull, true);\n", layout.low);
    if (layout.processParameters)
        source += std::format("static const bool rx_guest_process_parameters_registered = (rx::RegisterGuestProcessParameters(rx_module_base + {:#x}ull, {:#x}ull), true);\n",
                              layout.processParameters->first, layout.processParameters->second);
    if (tls.memorySize != 0)
        source += "static const bool rx_guest_tls_registered = (rx::RegisterGuestTls(rx_module_base + rx_guest_tls_address, rx_guest_tls_file_size, rx_guest_tls_memory_size, rx_guest_tls_alignment), true);\n";
    std::ofstream stream(directory / "Image.cpp", std::ios::binary);
    stream << source;
    if (!stream) throw std::runtime_error("cannot write Image.cpp");
}

}
