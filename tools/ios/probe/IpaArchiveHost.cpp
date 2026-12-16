#include "IpaArchive.hpp"
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2 && (argc != 4 || std::string(argv[1]) != "rewrite")) return 2;
    try {
        auto entries = RxIpa::Read(argv[argc == 2 ? 1 : 2]);
        if (argc == 4) RxIpa::Write(argv[3], entries);
        std::cout << entries.size() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
