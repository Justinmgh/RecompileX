#ifndef RX_IOS_IPA_ARCHIVE_HPP
#define RX_IOS_IPA_ARCHIVE_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
#include <atomic>

namespace RxIpa {

struct Entry {
    std::string path;
    std::vector<std::uint8_t> data;
    bool directory = false;
    std::uint32_t mode = 0;
};

struct Limits {
    std::uint64_t archiveBytes = 512ull * 1024 * 1024;
    std::uint64_t expandedBytes = 1024ull * 1024 * 1024;
    std::uint64_t entryBytes = 256ull * 1024 * 1024;
    std::uint32_t entries = 100000;
    const std::atomic_bool* cancelled = nullptr;
};

struct Template {
    std::string appRoot;
    std::string executablePath;
    std::string referencePath;
};

std::vector<Entry> Read(const std::filesystem::path& path, Limits limits = {});
void Write(const std::filesystem::path& path, const std::vector<Entry>& entries, Limits limits = {});
void Replace(std::vector<Entry>& entries, Entry replacement, Limits limits = {});
bool SafePath(const std::string& path);
Template ValidateApplicationTemplate(const std::vector<Entry>& entries, const std::string& bundleIdentifier,
                                     const std::string& executableName,
                                     const std::vector<std::string>& requiredFiles = {});
Template ValidateTemplate(const std::vector<Entry>& entries, const std::string& bundleIdentifier,
                          const std::string& executableName);

}

#endif
