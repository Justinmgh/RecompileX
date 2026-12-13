#include <cstdint>
#include <vector>

#if defined(_WIN32)
#define RX_LAUNCHER_VABI __attribute__((sysv_abi))
#else
#define RX_LAUNCHER_VABI
#endif

extern "C" std::uint64_t rx_module_base;
extern "C" const std::uint64_t rx_guest_entry;
extern "C" [[noreturn]] void RX_LAUNCHER_VABI EnterGuestMainStack_nid_no_patch(void* arguments, void (RX_LAUNCHER_VABI* entry)(void*));

int main(int argc, char** argv, char** environment) {
    static std::vector<std::uint64_t> arguments;
    arguments.push_back(static_cast<std::uint64_t>(argc));
    for (int index = 0; index < argc; ++index) arguments.push_back(reinterpret_cast<std::uint64_t>(argv[index]));
    arguments.push_back(0);
    for (char** variable = environment; variable != nullptr && *variable != nullptr; ++variable) arguments.push_back(reinterpret_cast<std::uint64_t>(*variable));
    arguments.push_back(0);
    const auto entry = reinterpret_cast<void (RX_LAUNCHER_VABI*)(void*)>(rx_module_base + rx_guest_entry);
    EnterGuestMainStack_nid_no_patch(arguments.data(), entry);
}
