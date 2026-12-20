#ifndef RX_IOS_PKG_INSPECTOR_HPP
#define RX_IOS_PKG_INSPECTOR_HPP

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace RxPkg {

enum class PackageFormat { Unknown, OrdinaryArchive, Ps4Package, Ps5Finalized, Ps5Patch, Ps5MetadataContainer };
enum class AccessState { Accessible, Protected, Unsupported, Unavailable, Incomplete, Malformed, NotPresent, Cancelled };
enum class ContentClass { Unknown, BaseGame, Update, Dlc };

struct PackageEntry {
    std::uint32_t id = 0;
    std::string name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
    bool encrypted = false;
};

struct Inspection {
    PackageFormat format = PackageFormat::Unknown;
    AccessState state = AccessState::Unsupported;
    AccessState metadata = AccessState::Unavailable;
    AccessState payload = AccessState::Unsupported;
    ContentClass contentClass = ContentClass::Unknown;
    std::uint64_t fileBytes = 0;
    std::uint64_t metadataOffset = 0;
    std::uint64_t payloadOffset = 0;
    std::uint64_t payloadBytes = 0;
    std::uint32_t contentType = 0;
    std::uint32_t contentFlags = 0;
    std::uint8_t signedByte = 0;
    std::uint16_t formatVersion = 0;
    std::string titleId;
    std::string contentId;
    std::string version;
    std::string diagnostic;
    std::vector<PackageEntry> entries;
};

struct InspectLimits {
    std::uint32_t entries = 65536;
    std::uint64_t metadataBytes = 64ull << 20;
    const std::atomic_bool* cancelled = nullptr;
};

struct ExtractLimits {
    std::uint64_t entryBytes = 1ull << 30;
    std::uint64_t expandedBytes = 3ull << 30;
    std::uint64_t freeStorageReserve = 64ull << 20;
    std::uint32_t chunkBytes = 256u << 10;
    const std::atomic_bool* cancelled = nullptr;
    std::function<void(std::uint64_t done, std::uint64_t total)> progress;
};

struct Extraction {
    std::filesystem::path directory;
    std::uint32_t files = 0;
    std::uint64_t bytes = 0;
    bool gameDirectoryReady = false;
    std::string titleId;
};

Inspection InspectPackage(const std::filesystem::path& path, const InspectLimits& limits = {});
Extraction ExtractPlaintextMetadata(const std::filesystem::path& path, const std::filesystem::path& output,
                                    const ExtractLimits& limits = {});
bool ValidateGameDirectory(const std::filesystem::path& path, const std::string& expectedTitleId = {});
std::string FormatName(PackageFormat format);
std::string AccessName(AccessState state);
std::string ContentClassName(ContentClass value);

}

#endif
