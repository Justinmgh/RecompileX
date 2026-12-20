#include "PkgInspector.hpp"
#include <atomic>
#include <iostream>
#include <limits>
#include <string>

namespace {

std::string Quote(const std::string& value) {
    std::string result = "\"";
    for (const char character : value) {
        if (character == '"' || character == '\\') result.push_back('\\');
        if (character == '\n') result += "\\n";
        else if (character == '\r') result += "\\r";
        else result.push_back(character);
    }
    result.push_back('"');
    return result;
}

void Print(const RxPkg::Inspection& value) {
    std::cout << "{\"format\":" << Quote(RxPkg::FormatName(value.format)) << ",\"state\":" << Quote(RxPkg::AccessName(value.state))
              << ",\"metadata\":" << Quote(RxPkg::AccessName(value.metadata)) << ",\"payload\":" << Quote(RxPkg::AccessName(value.payload))
              << ",\"contentClass\":" << Quote(RxPkg::ContentClassName(value.contentClass)) << ",\"titleId\":" << Quote(value.titleId)
              << ",\"contentId\":" << Quote(value.contentId) << ",\"version\":" << Quote(value.version)
              << ",\"entries\":" << value.entries.size() << ",\"diagnostic\":" << Quote(value.diagnostic) << "}\n";
}

}

int main(int argc, char** argv) {
    try {
        const std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "inspect" && argc == 3) {
            Print(RxPkg::InspectPackage(argv[2]));
            return 0;
        }
        if (mode == "inspect-cancel" && argc == 3) {
            std::atomic_bool cancelled{true};
            RxPkg::InspectLimits limits;
            limits.cancelled = &cancelled;
            Print(RxPkg::InspectPackage(argv[2], limits));
            return 0;
        }
        if (mode == "extract" && argc == 4) {
            const auto result = RxPkg::ExtractPlaintextMetadata(argv[2], argv[3]);
            std::cout << "{\"files\":" << result.files << ",\"bytes\":" << result.bytes
                      << ",\"gameDirectoryReady\":" << (result.gameDirectoryReady ? "true" : "false")
                      << ",\"titleId\":" << Quote(result.titleId) << "}\n";
            return 0;
        }
        if (mode == "extract-cancel" && argc == 4) {
            std::atomic_bool cancelled{false};
            RxPkg::ExtractLimits limits;
            limits.chunkBytes = 4096;
            limits.cancelled = &cancelled;
            limits.progress = [&](std::uint64_t, std::uint64_t) { cancelled.store(true, std::memory_order_release); };
            RxPkg::ExtractPlaintextMetadata(argv[2], argv[3], limits);
            return 3;
        }
        if (mode == "extract-no-space" && argc == 4) {
            RxPkg::ExtractLimits limits;
            limits.freeStorageReserve = std::numeric_limits<std::uint64_t>::max();
            RxPkg::ExtractPlaintextMetadata(argv[2], argv[3], limits);
            return 3;
        }
        if (mode == "extract-large-chunk" && argc == 4) {
            RxPkg::ExtractLimits limits;
            limits.chunkBytes = 5u << 20;
            RxPkg::ExtractPlaintextMetadata(argv[2], argv[3], limits);
            return 3;
        }
        if (mode == "validate-game" && (argc == 3 || argc == 4)) {
            std::cout << (RxPkg::ValidateGameDirectory(argv[2], argc == 4 ? argv[3] : "") ? "true\n" : "false\n");
            return 0;
        }
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
