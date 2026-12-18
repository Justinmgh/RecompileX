#include "GamePackage.hpp"
#include <iostream>
#include <string>

namespace {

void PrintLibrary(const RxIpa::GameLibrary& library) {
    std::cout << "{\"sha256\":\"" << library.sha256 << "\",\"bytes\":" << library.bytes
              << ",\"minimumOS\":" << library.minimumOS << ",\"sdk\":" << library.sdk
              << ",\"codeSignature\":" << (library.codeSignature ? "true" : "false")
              << ",\"dependencies\":" << library.dependencies.size() << "}";
}

}

int main(int argc, char** argv) {
    try {
        const std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "package" && argc == 6) {
            const auto package = RxIpa::PackageGame(argv[2], argv[3], argv[4], argv[5]);
            std::cout << "{\"ipaSHA256\":\"" << package.ipaSHA256 << "\",\"ipaBytes\":" << package.ipaBytes
                      << ",\"ipaEntries\":" << package.ipaEntries << ",\"baseEntries\":" << package.base.entries
                      << ",\"appRoot\":\"" << package.base.appRoot << "\",\"replaced\":"
                      << (package.base.hasGameLibrary ? "true" : "false") << ",\"library\":";
            PrintLibrary(package.library);
            std::cout << "}\n";
            return 0;
        }
        if (mode == "library" && (argc == 8 || argc == 9)) {
            RxIpa::PackageOptions options;
            options.game = {argv[6], argv[7]};
            if (argc == 9) options.playerUpdate = argv[8];
            const auto package = RxIpa::PackageGame(argv[2], argv[3], argv[4], argv[5], options);
            std::cout << "{\"ipaSHA256\":\"" << package.ipaSHA256 << "\",\"libraryLayout\":" << (package.libraryLayout ? "true" : "false")
                      << ",\"playerUpdated\":" << (package.playerUpdated ? "true" : "false") << ",\"gameMember\":\"" << package.gameMember
                      << "\",\"games\":[";
            for (std::size_t index = 0; index < package.games.size(); ++index)
                std::cout << (index ? "," : "") << "\"" << package.games[index] << "\"";
            std::cout << "]}\n";
            return 0;
        }
        if (mode == "wrap" && argc == 5) {
            const auto wrapped = RxIpa::WrapStored(argv[2], argv[3], argv[4]);
            std::cout << "{\"sha256\":\"" << wrapped.sha256 << "\",\"bytes\":" << wrapped.bytes
                      << ",\"innerSHA256\":\"" << wrapped.innerSHA256 << "\"}\n";
            return 0;
        }
        if (mode == "update" && argc == 6) {
            const auto package = RxIpa::UpdatePlayer(argv[2], argv[3], argv[4], argv[5]);
            std::cout << "{\"ipaSHA256\":\"" << package.ipaSHA256 << "\",\"playerUpdated\":" << (package.playerUpdated ? "true" : "false")
                      << ",\"gameMember\":\"" << package.gameMember << "\",\"games\":[";
            for (std::size_t index = 0; index < package.games.size(); ++index)
                std::cout << (index ? "," : "") << "\"" << package.games[index] << "\"";
            std::cout << "]}\n";
            return 0;
        }
        if (mode == "install" && argc >= 6) {
            const std::vector<std::string> frameworks(argv + 6, argv + argc);
            const auto installed = RxIpa::InstallGameFile(argv[2], {argv[3], argv[4]}, argv[5], frameworks);
            std::cout << "{\"library\":\"" << installed.library.filename().string() << "\",\"metadata\":\""
                      << installed.metadata.filename().string() << "\",\"sha256\":\"" << installed.sha256
                      << "\",\"bytes\":" << installed.bytes << "}\n";
            return 0;
        }
        if (mode == "sha256" && argc == 3) {
            std::cout << RxIpa::FileSha256(argv[2]) << '\n';
            return 0;
        }
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
