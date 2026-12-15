#include "Probe.hpp"
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    if (argc == 3 && (std::string(argv[1]) == "--check" || std::string(argv[1]) == "--interpret")) {
        std::ifstream input(argv[2], std::ios::binary);
        if (!input) return 2;
        const std::vector<std::uint8_t> image(std::istreambuf_iterator<char>{input}, {});
        try {
            if (std::string(argv[1]) == "--interpret")
                std::cout << InterpretProbe(image) << '\n';
            else
                std::cout << SignatureSummary(image, true) << '\n';
            return 0;
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            return 1;
        }
    }
    if (argc != 2) return 2;
    const auto bytes = BuildProbe(42);
    std::ofstream output(argv[1], std::ios::binary);
    output.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    output.close();
    return output ? 0 : 1;
}
