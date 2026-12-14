#include "Probe.hpp"
#include <fstream>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto bytes = BuildProbe(42);
    std::ofstream output(argv[1], std::ios::binary);
    output.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    output.close();
    return output ? 0 : 1;
}
