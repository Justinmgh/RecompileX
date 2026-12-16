#include "Probe.hpp"
#include <elfpatcher/macos/MacOsCodeSignature.hpp>
#include <algorithm>
#include <bit>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {

enum LoadCommand : std::uint32_t {
    Segment64 = 0x19,
    ChainedFixups = 0x80000034,
    ExportsTrie = 0x80000033,
    SymbolTable = 0x2,
    DynamicSymbolTable = 0xb,
    LibraryId = 0xd,
    LoadLibrary = 0xc,
    Uuid = 0x1b,
    BuildVersion = 0x32,
    CodeSignature = 0x1d
};

constexpr std::uint32_t Text = 0x4000;
constexpr std::uint32_t LinkEdit = 0x8000;
constexpr std::uint32_t Exports = LinkEdit + 48;
constexpr std::uint32_t Symbols = Exports + 24;
constexpr std::uint32_t Strings = Symbols + 16;
constexpr std::uint32_t Signature = Strings + 24;

class Image {
public:
    std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(Signature);

    void Word(std::size_t offset, std::uint32_t value) {
        static_assert(std::endian::native == std::endian::little);
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    }

    void Name(std::size_t offset, std::string_view value) {
        std::memcpy(bytes.data() + offset, value.data(), value.size());
    }

    std::size_t Command(std::uint32_t type, std::uint32_t size) {
        const auto offset = next;
        Word(offset, type);
        Word(offset + 4, size);
        next += size;
        Word(16, ++count);
        Word(20, next - 32);
        return offset;
    }

    void Data(std::uint32_t type, std::uint32_t offset, std::uint32_t bytes) {
        const auto command = Command(type, 16);
        Word(command + 8, offset);
        Word(command + 12, bytes);
    }

    void Library(std::uint32_t type, std::string_view path) {
        const auto command = Command(type, (24 + path.size() + 8) & ~7u);
        Word(command + 8, 24);
        Name(command + 24, path);
    }

private:
    std::uint32_t next = 32;
    std::uint32_t count = 0;
};

}

std::uint32_t InterpretProbe(std::span<const std::uint8_t> image) {
    if (image.size() < Text + 8) throw std::runtime_error("Truncated probe instructions");
    std::uint32_t words[2];
    std::memcpy(words, image.data() + Text, sizeof(words));
    if ((words[0] & 0xffe0001f) != 0x52800000 || words[1] != 0xd65f03c0)
        throw std::runtime_error("Unsupported probe instructions");
    return (words[0] >> 5) & 0xffff;
}

std::string Sha256Hex(std::span<const std::uint8_t> bytes) {
    static constexpr char Digits[] = "0123456789abcdef";
    const auto digest = Elfpatcher::MacOs::Sha256(bytes.data(), bytes.size());
    std::string result;
    result.reserve(digest.size() * 2);
    for (const auto byte : digest) {
        result.push_back(Digits[byte >> 4]);
        result.push_back(Digits[byte & 15]);
    }
    return result;
}

std::vector<std::uint8_t> BuildProbe(std::uint16_t challenge) {
    const std::string identifier = "RxProbe";
    const auto signatureSize = Elfpatcher::MacOs::CodeSignatureSize(Signature, identifier);
    if (signatureSize > std::numeric_limits<std::uint32_t>::max() - Signature)
        throw std::runtime_error("Generated probe signature exceeds the Mach-O load-command limit");
    const auto signatureSize32 = static_cast<std::uint32_t>(signatureSize);
    Image image;
    image.Word(0, 0xfeedfacf);
    image.Word(4, 0x0100000c);
    image.Word(12, 6);
    image.Word(24, 0x100085);

    const auto text = image.Command(Segment64, 152);
    image.Name(text + 8, "__TEXT");
    image.Word(text + 32, LinkEdit);
    image.Word(text + 48, LinkEdit);
    image.Word(text + 56, 5);
    image.Word(text + 60, 5);
    image.Word(text + 64, 1);
    const auto section = text + 72;
    image.Name(section, "__text");
    image.Name(section + 16, "__TEXT");
    image.Word(section + 32, Text);
    image.Word(section + 40, 8);
    image.Word(section + 48, Text);
    image.Word(section + 52, 2);
    image.Word(section + 64, 0x80000400);

    const auto link = image.Command(Segment64, 72);
    image.Name(link + 8, "__LINKEDIT");
    image.Word(link + 24, LinkEdit);
    image.Word(link + 32, 0x4000);
    image.Word(link + 40, LinkEdit);
    image.Word(link + 48, Signature + signatureSize32 - LinkEdit);
    image.Word(link + 56, 1);
    image.Word(link + 60, 1);

    image.Data(ChainedFixups, LinkEdit, 48);
    image.Data(ExportsTrie, Exports, 24);
    const auto symbols = image.Command(SymbolTable, 24);
    image.Word(symbols + 8, Symbols);
    image.Word(symbols + 12, 1);
    image.Word(symbols + 16, Strings);
    image.Word(symbols + 20, 24);
    const auto dynamic = image.Command(DynamicSymbolTable, 80);
    image.Word(dynamic + 20, 1);
    image.Word(dynamic + 24, 1);
    image.Library(LibraryId, "@rpath/RxProbe.dylib");
    image.Library(LoadLibrary, "/usr/lib/libSystem.B.dylib");
    const auto uuid = image.Command(Uuid, 24);
    const auto version = image.Command(BuildVersion, 24);
    image.Word(version + 8, 2);
    image.Word(version + 12, 18u << 16);
    image.Word(version + 16, 18u << 16);
    image.Data(CodeSignature, Signature, signatureSize32);

    constexpr std::uint32_t MovzW0 = 0x52800000;
    constexpr std::uint32_t Ret = 0xd65f03c0;
    image.Word(Text, MovzW0 | (static_cast<std::uint32_t>(challenge) << 5));
    image.Word(Text + 4, Ret);
    image.Word(LinkEdit + 4, 32);
    image.Word(LinkEdit + 8, 48);
    image.Word(LinkEdit + 12, 48);
    image.Word(LinkEdit + 20, 1);
    image.Word(LinkEdit + 32, 2);

    constexpr std::string_view name = "_rx_probe";
    image.bytes[Exports + 1] = 1;
    image.Name(Exports + 2, name);
    const auto terminal = name.size() + 4;
    image.bytes[Exports + terminal - 1] = static_cast<std::uint8_t>(terminal);
    image.bytes[Exports + terminal] = 4;
    static_assert(Text >= 0x4000 && Text < 0x200000);
    image.bytes[Exports + terminal + 2] = static_cast<std::uint8_t>((Text & 0x7f) | 0x80);
    image.bytes[Exports + terminal + 3] = static_cast<std::uint8_t>(((Text >> 7) & 0x7f) | 0x80);
    image.bytes[Exports + terminal + 4] = static_cast<std::uint8_t>(Text >> 14);
    image.Word(Symbols, 1);
    image.Word(Symbols + 4, 0x10f);
    image.Word(Symbols + 8, Text);
    image.Name(Strings + 1, name);
    const auto digest = Elfpatcher::MacOs::Sha256(image.bytes.data(), image.bytes.size());
    std::copy_n(digest.begin(), 16, image.bytes.data() + uuid + 8);
    Elfpatcher::MacOs::AppendCodeSignature(image.bytes, identifier, 0, LinkEdit, false);
    return image.bytes;
}
