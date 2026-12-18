#include "LinkInputs.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string Json(const std::string& text) {
    std::string quoted = "\"";
    for (const auto character : text) {
        const auto byte = static_cast<unsigned char>(character);
        if (character == '"' || character == '\\') {
            quoted += '\\';
            quoted += character;
        } else if (byte < 0x20) {
            char escaped[8];
            std::snprintf(escaped, sizeof escaped, "\\u%04x", byte);
            quoted += escaped;
        } else {
            quoted += character;
        }
    }
    return quoted + '"';
}

std::string Json(const std::vector<std::string>& items) {
    std::string list = "[";
    for (std::size_t index = 0; index < items.size(); ++index) list += (index ? "," : "") + Json(items[index]);
    return list + "]";
}

std::vector<std::uint8_t> Read(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot open " + path.string());
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file), {});
}

}

int main(int argc, char** argv) {
    try {
        const std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "stub" && argc == 4) {
            const std::filesystem::path input = argv[2];
            const auto library = RxIpa::ReadLinkLibrary(Read(input), input.filename().string());
            if (std::filesystem::exists(argv[3])) throw std::runtime_error("refusing to overwrite the stub output");
            std::ofstream output(argv[3], std::ios::binary);
            output.write(reinterpret_cast<const char*>(library.stub.data()), static_cast<std::streamsize>(library.stub.size()));
            if (!output) throw std::runtime_error("cannot write the stub");
            std::cout << "{\"installName\":" << Json(library.installName) << ",\"exports\":" << Json(library.exports)
                      << ",\"stubBytes\":" << library.stub.size() << "}\n";
            return 0;
        }
        if (mode == "symbols" && argc == 3) {
            const std::filesystem::path input = argv[2];
            const auto symbols = RxIpa::ReadObjectSymbols(Read(input), input.filename().string());
            std::cout << "{\"defined\":" << Json(symbols.defined) << ",\"undefined\":" << Json(symbols.undefined) << "}\n";
            return 0;
        }
        if (mode == "needed" && argc == 3) {
            std::cout << Json(RxIpa::ReadNeededLibraries(Read(argv[2]))) << '\n';
            return 0;
        }
        if ((mode == "write" && argc >= 7) || (mode == "write-system" && argc >= 8)) {
            const auto first = mode == "write" ? 2 : 3;
            std::vector<std::filesystem::path> objects(argv + first + 4, argv + argc);
            RxIpa::SystemLookup lookup;
            if (mode == "write-system") {
                std::set<std::string> known;
                std::string list = argv[2];
                for (std::size_t start = 0; start <= list.size();) {
                    const auto end = std::min(list.find(',', start), list.size());
                    if (end > start) known.insert(list.substr(start, end - start));
                    start = end + 1;
                }
                lookup = [known](const std::string& symbol) { return known.contains(symbol); };
            }
            const auto inputs = RxIpa::WriteLinkInputs(argv[first], argv[first + 1], objects, argv[first + 2], argv[first + 3], {}, lookup);
            std::cout << "{\"libraries\":" << Json(inputs.plan.libraries) << ",\"system\":" << Json(inputs.plan.system)
                      << ",\"missing\":" << Json(inputs.plan.missing) << ",\"missingSource\":" << Json(inputs.missingSource)
                      << ",\"files\":" << Json(inputs.files) << ",\"objects\":" << inputs.objects
                      << ",\"neededSymbols\":" << inputs.neededSymbols << ",\"librariesRead\":" << inputs.librariesRead
                      << ",\"stubBytes\":" << inputs.stubBytes << "}\n";
            return 0;
        }
        std::cerr << "usage: link_inputs_host stub <library> <output> | symbols <object> | needed <elf> | "
                     "write <base.ipa> <executable> <application.elf> <output-directory> <object>... | "
                     "write-system <system,symbols> <base.ipa> <executable> <application.elf> <output-directory> <object>...\n";
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
