#ifndef RX_IOS_LINK_INPUTS_HPP
#define RX_IOS_LINK_INPUTS_HPP

#include "GamePackage.hpp"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <vector>

namespace RxIpa {

struct LinkLibrary {
    std::string file;
    std::string installName;
    std::vector<std::string> exports;
    std::vector<std::uint8_t> stub;
};

struct ObjectSymbols {
    std::vector<std::string> defined;
    std::vector<std::string> undefined;
};

struct LinkPlan {
    std::vector<std::string> libraries;
    std::vector<std::string> system;
    std::vector<std::string> missing;
};

struct LinkInputs {
    LinkPlan plan;
    std::vector<std::string> files;
    std::uint32_t objects = 0;
    std::uint32_t neededSymbols = 0;
    std::uint32_t librariesRead = 0;
    std::uint64_t stubBytes = 0;
    std::string missingSource;
};

inline constexpr const char* RuntimeLibraryName = "librx_runtime.dylib";
inline constexpr const char* SystemStubName = "libSystem.tbd";
inline constexpr const char* MissingImportsSourceName = "MissingImports.s";
inline constexpr const char* MissingImportHandler = "_NotImplemented_nid_no_patch";

using SystemLookup = std::function<bool(const std::string& symbol)>;

SystemLookup DeviceSystemLookup();

LinkLibrary ReadLinkLibrary(std::span<const std::uint8_t> image, const std::string& file);
ObjectSymbols ReadObjectSymbols(std::span<const std::uint8_t> object, const std::string& label);
std::vector<std::string> ReadNeededLibraries(std::span<const std::uint8_t> elf);
std::vector<std::string> NeededSymbols(const std::vector<ObjectSymbols>& objects);
LinkPlan PlanLink(const std::vector<std::string>& needed, const std::vector<std::string>& neededLibraries,
                  const std::vector<LinkLibrary>& libraries, const LinkLibrary& runtime, const SystemLookup& system = {});
std::string SystemStub(const std::vector<std::string>& symbols);
std::string MissingImportsSource(const std::vector<std::string>& symbols);
LinkInputs WriteLinkInputs(const std::filesystem::path& baseIpa, const std::string& executableName,
                           const std::vector<std::filesystem::path>& objects, const std::filesystem::path& application,
                           const std::filesystem::path& outputDirectory, const StreamLimits& limits = {},
                           const SystemLookup& system = {});

}

#endif
