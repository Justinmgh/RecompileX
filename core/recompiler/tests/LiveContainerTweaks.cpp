#include "../player/LiveContainerTweaks.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <unistd.h>

namespace {

void Check(bool condition, const char* what) {
    if (condition) return;
    std::fprintf(stderr, "failed: %s\n", what);
    std::exit(1);
}

}

int main() {
    using rx::player::LiveContainerTweaksFolder;
    namespace fs = std::filesystem;
    const fs::path home = fs::temp_directory_path() / ("rx-lc-home-" + std::to_string(getpid()));
    fs::remove_all(home);
    fs::create_directories(home / "Documents");
    const std::string homeText = home.string();
    Check(!LiveContainerTweaksFolder(nullptr, nullptr), "nothing set");
    Check(!LiveContainerTweaksFolder("", ""), "empty values");
    Check(!LiveContainerTweaksFolder(nullptr, homeText.c_str()), "home without a Tweaks folder");
    fs::create_directories(home / "Documents" / "Tweaks");
    const auto fromHome = LiveContainerTweaksFolder(nullptr, homeText.c_str());
    Check(fromHome && *fromHome == home / "Documents" / "Tweaks", "Tweaks folder under LiveContainer's home");
    const auto fromGlobal = LiveContainerTweaksFolder("/lc/group/Tweaks", homeText.c_str());
    Check(fromGlobal && *fromGlobal == fs::path("/lc/group/Tweaks"), "global folder wins while it is still set");
    const auto emptyGlobal = LiveContainerTweaksFolder("", homeText.c_str());
    Check(emptyGlobal && *emptyGlobal == home / "Documents" / "Tweaks", "empty global folder falls back to home");
    fs::remove_all(home / "Documents" / "Tweaks");
    fs::create_directories(home / "Documents");
    {
        FILE* file = std::fopen((home / "Documents" / "Tweaks").string().c_str(), "w");
        Check(file != nullptr, "create a file named Tweaks");
        std::fclose(file);
    }
    Check(!LiveContainerTweaksFolder(nullptr, homeText.c_str()), "a file named Tweaks is not a folder");
    fs::remove_all(home);
    std::puts("ok LiveContainer Tweaks folder");
    return 0;
}
