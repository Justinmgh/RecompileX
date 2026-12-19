#pragma once

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <system_error>

namespace rx::player {

inline std::optional<std::filesystem::path> LiveContainerTweaksFolder(const char* global, const char* home) {
    if (global != nullptr && *global != '\0') return std::filesystem::path(global);
    if (home == nullptr || *home == '\0') return std::nullopt;
    std::filesystem::path folder = std::filesystem::path(home) / "Documents" / "Tweaks";
    std::error_code error;
    if (!std::filesystem::is_directory(folder, error)) return std::nullopt;
    return folder;
}

inline std::optional<std::filesystem::path> LiveContainerTweaksFolder() {
    return LiveContainerTweaksFolder(std::getenv("LC_GLOBAL_TWEAKS_FOLDER"), std::getenv("LC_HOME_PATH"));
}

}
