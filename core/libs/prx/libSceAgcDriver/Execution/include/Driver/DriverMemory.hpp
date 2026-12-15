#ifndef CORE_LIBS_PRX_LIBSCEAGCDRIVER_EXECUTION_INCLUDE_DRIVER_DRIVERMEMORY_HPP
#define CORE_LIBS_PRX_LIBSCEAGCDRIVER_EXECUTION_INCLUDE_DRIVER_DRIVERMEMORY_HPP

#ifdef __APPLE__

#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace AgcDriver::DriverDetail {

constexpr std::uint64_t Ps5DriverMemoryBase = 0xfe0000000ull;
constexpr std::uint64_t DriverMemorySpan = 2u << 20u;

constexpr std::uint64_t RetargetPs5DriverMemory(std::uint64_t address, std::uint64_t driverMemoryBase) {
    return address >= Ps5DriverMemoryBase && address - Ps5DriverMemoryBase < DriverMemorySpan ? address - Ps5DriverMemoryBase + driverMemoryBase : address;
}

inline std::vector<std::uint32_t> RetargetPs5DriverUserData(std::span<const std::uint32_t> userData, std::uint32_t userDataBaseRegister, std::span<const std::uint32_t> pointerRegisters, std::span<const std::uint32_t> descriptorRegisters, std::uint64_t driverMemoryBase) {
    std::vector<std::uint32_t> relocated(userData.begin(), userData.end());
    const auto slotFor = [&](std::uint32_t reg) {
        if (reg < userDataBaseRegister) throw std::logic_error("an AGC driver pointer register is below the shader user data");
        const auto slot = static_cast<std::size_t>(reg - userDataBaseRegister);
        if (slot >= relocated.size() || relocated.size() - slot < 2u) throw std::logic_error("an AGC driver pointer is outside the shader user data");
        return slot;
    };
    for (const auto reg : pointerRegisters) {
        const auto slot = slotFor(reg);
        const auto address = static_cast<std::uint64_t>(relocated[slot]) | static_cast<std::uint64_t>(relocated[slot + 1u]) << 32u;
        const auto target = RetargetPs5DriverMemory(address, driverMemoryBase);
        relocated[slot] = static_cast<std::uint32_t>(target);
        relocated[slot + 1u] = static_cast<std::uint32_t>(target >> 32u);
    }
    for (const auto reg : descriptorRegisters) {
        const auto slot = slotFor(reg);
        const auto upper = relocated[slot + 1u];
        const auto address = (static_cast<std::uint64_t>(relocated[slot]) | static_cast<std::uint64_t>(upper) << 32u) & 0xFFFFFFFFFFFFull;
        const auto target = RetargetPs5DriverMemory(address, driverMemoryBase);
        relocated[slot] = static_cast<std::uint32_t>(target);
        relocated[slot + 1u] = (upper & 0xffff0000u) | (static_cast<std::uint32_t>(target >> 32u) & 0x0000ffffu);
    }
    return relocated;
}

std::uint64_t DriverMemoryBase();
std::uint64_t RetargetPs5DriverMemory(std::uint64_t address);

}

#endif

#endif
