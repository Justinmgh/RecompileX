#include "Probe.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <sstream>
#include <stdexcept>
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#else
#include <elfpatcher/macos/MacOsCodeSignature.hpp>
#endif

namespace {

using Bytes = std::span<const std::uint8_t>;

void require(bool valid, const char* field) {
    if (!valid) throw std::runtime_error(field);
}

std::uint32_t read32(Bytes bytes, std::size_t offset, bool big = true) {
    require(offset <= bytes.size() && bytes.size() - offset >= 4, "Truncated field");
    std::uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i)
        value = (value << 8) | bytes[offset + (big ? i : 3 - i)];
    return value;
}

std::array<std::uint8_t, 32> hashPage(Bytes bytes) {
#ifdef __APPLE__
    std::array<std::uint8_t, 32> hash{};
    CC_SHA256(bytes.data(), static_cast<CC_LONG>(bytes.size()), hash.data());
    return hash;
#else
    return Elfpatcher::MacOs::Sha256(bytes.data(), bytes.size());
#endif
}

}

std::string SignatureSummary(Bytes image, bool generated) {
    require(read32(image, 0, false) == 0xfeedfacf && read32(image, 4, false) == 0x100000c &&
            read32(image, 12, false) == 6, "Expected thin ARM64 dylib");
    const auto count = read32(image, 16, false);
    const std::size_t end = 32ull + read32(image, 20, false);
    require(end <= image.size(), "Load commands outside file");
    std::size_t pos = 32, offset = 0, size = 0, text = 0, link = 0;
    bool ios = false;
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto command = read32(image, pos, false);
        const auto length = read32(image, pos + 4, false);
        require(length >= 8 && length % 8 == 0 && length <= end - pos, "Load command size");
        const auto data = image.subspan(pos, length);
        if (command == 0x1d) {
            require(length == 16 && !offset, "LC_CODE_SIGNATURE");
            offset = read32(data, 8, false);
            size = read32(data, 12, false);
        } else if (command == 0x32) {
            ios = read32(data, 8, false) == 2;
        } else if (command == 0x19) {
            require(length >= 72, "LC_SEGMENT_64");
            const auto start = read32(data, 40, false);
            const auto bytes = read32(data, 48, false);
            require(!read32(data, 44, false) && !read32(data, 52, false) && start <= image.size() &&
                    bytes <= image.size() - start, "Segment file range");
            if (!std::memcmp(data.data() + 8, "__TEXT", 7)) {
                require(start == 0 && read32(data, 60, false) == 5, "Text protection or offset");
                text = bytes;
            } else if (!std::memcmp(data.data() + 8, "__LINKEDIT", 11)) {
                require(start + std::size_t(bytes) == image.size(), "Linkedit extent");
                link = start;
            }
        }
        pos += length;
    }
    require(pos == end && ios && text >= end && link >= text, "iOS segment layout");
    require(offset >= link && offset % 16 == 0 && offset + size == image.size(), "Signature range or absent");
    const auto signature = image.subspan(offset, size);
    const std::size_t used = read32(signature, 4);
    const auto slots = read32(signature, 8);
    require(read32(signature, 0) == 0xfade0cc0 && used <= size && 12ull + 8ull * slots <= used,
            "SuperBlob header");
    Bytes cd, requirements;
    std::size_t cms = 0, previousEnd = 12ull + 8ull * slots;
    for (std::size_t i = 0; i < slots; ++i) {
        const auto type = read32(signature, 12 + 8 * i);
        const std::size_t start = read32(signature, 16 + 8 * i);
        const auto length = read32(signature, start + 4);
        require(start >= 12ull + 8ull * slots && length >= 8 && start + length <= used, "Blob bounds");
        if (generated) {
            constexpr std::array<unsigned, 3> order = {0, 2, 0x10000};
            require(i < order.size() && type == order[i] && start == previousEnd, "Probe slot layout");
            previousEnd = start + length;
        }
        const auto blob = signature.subspan(start, length);
        if (type == 0) {
            require(cd.empty() && read32(blob, 0) == 0xfade0c02, "Primary CodeDirectory");
            cd = blob;
        } else if (type == 2) {
            require(read32(blob, 0) == 0xfade0c01, "Requirements");
            requirements = blob;
        } else if (type == 0x10000) {
            require(read32(blob, 0) == 0xfade0b01, "CMS wrapper");
            cms = length - 8;
        }
    }
    const auto version = read32(cd, 8);
    const auto flags = read32(cd, 12);
    const std::size_t hashes = read32(cd, 16), ident = read32(cd, 20);
    const std::size_t special = read32(cd, 24), pages = read32(cd, 28);
    require(cd.size() >= 88 && version >= 0x20400 && cd[36] == 32 && cd[37] == 2 &&
            (cd[39] == 12 || cd[39] == 14), "Unsupported CodeDirectory or hash scheme");
    const std::size_t page = 1u << cd[39];
    require(read32(cd, 32) == offset && pages == (offset + page - 1) / page &&
            hashes + pages * 32 <= cd.size() && ident >= 88 && ident + special * 32 < hashes &&
            std::memchr(cd.data() + ident, 0, hashes - special * 32 - ident), "CodeDirectory bounds");
    require(!read32(cd, 64) && !read32(cd, 68) && !read32(cd, 72) && read32(cd, 76) == text &&
            !(read32(cd, 84) & 1), "Dylib executable segment");
    if (generated) {
        require(previousEnd == used && size == ((used + 15) & ~std::size_t{15}) &&
                std::all_of(signature.begin() + used, signature.end(), [](auto b) { return b == 0; }),
                "Probe signature padding");
        require(version == 0x20400 && flags == 0x20002 && !cms && slots == 3 && special == 2 &&
                ident == 88 && hashes == 160 && hashes + pages * 32 == cd.size() &&
                cd[38] == 0 && page == 4096 && requirements.size() == 12 && !read32(requirements, 8) &&
                std::all_of(cd.begin() + 40, cd.begin() + 64, [](auto b) { return b == 0; }) &&
                !read32(cd, 80) && !read32(cd, 84) &&
                !std::strcmp(reinterpret_cast<const char*>(cd.data() + ident), "RxProbe"), "Ad hoc profile");
        require(std::all_of(cd.begin() + hashes - 32, cd.begin() + hashes, [](auto b) { return b == 0; }),
                "Unexpected Info slot");
    }
    if (!requirements.empty()) {
        const auto digest = hashPage(requirements);
        require(special >= 2 && std::equal(digest.begin(), digest.end(), cd.begin() + hashes - 64),
                "Requirements hash");
    }
    for (std::size_t i = 0; i < pages; ++i) {
        const auto digest = hashPage(image.subspan(i * page, std::min(page, offset - i * page)));
        if (!std::equal(digest.begin(), digest.end(), cd.begin() + hashes + i * 32))
            throw std::runtime_error("SHA-256 mismatch on page " + std::to_string(i));
    }
    std::ostringstream out;
    out << "ARM64 iOS dylib, signature 0x" << std::hex << offset << " + 0x" << size
        << ", CD 0x" << version << ", flags 0x" << flags << std::dec
        << ", team field " << (read32(cd, 48) ? "present" : "absent")
        << ", CMS " << cms << " bytes, SHA-256 OK (" << pages << " pages of " << page << ")";
    return out.str();
}
