#include "prx/libSceAgcDriver/Execution/include/Driver.hpp"
#include "prx/libSceAgcDriver/Execution/include/GuestMemory.hpp"
#include "prx/libSceAgcDriver/Graphics/include/Draw.hpp"
#include "prx/libc/include/GuestArena.hpp"
#include "prx/libc/include/GuestWriteWatch.hpp"
#include "SceShaders.hpp"
#include "VulkanTestDevice.hpp"
#ifdef __APPLE__
#include "prx/libSceAgcDriver/Execution/include/Driver/DriverMemory.hpp"
#endif
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using AgcDriver::Graphics::Require;

constexpr std::uint32_t Threads = 64;
constexpr std::uint32_t Untouched = 0xcafebabeu;
constexpr std::uint32_t Marker = 0x55u;
constexpr std::uint64_t FsTableOffset = 0x40000ull;
constexpr std::size_t DriverMemoryBytes = 2u << 20u;

alignas(256) constexpr std::array<std::uint32_t, 32> Caller{
    0x34040082u, 0x7e0202ffu, 0x00000055u, 0xbeea03ffu, 0xe0040000u, 0xbeeb038fu, 0xf4080235u, 0xfa000000u, 0xbf8cc07fu, 0xf4240384u,
    0xfa000020u, 0xbf8cc07fu, 0xbf130e80u, 0xbf840006u, 0xf4240404u, 0xfa000028u, 0xbf8cc07fu, 0xbe8e210eu, 0xe0701000u, 0x80010102u,
    0xbf810000u, 0xbf9f0000u};
alignas(256) constexpr auto UserDataCaller = [] {
    auto code = Caller;
    code[3] = 0xbf800000u;
    code[4] = 0xbf800000u;
    code[5] = 0xbf800000u;
    return code;
}();
alignas(256) std::array<std::uint32_t, Threads> Output{};

std::vector<std::uint32_t> Commands(bool userDataTable) {
    std::vector<std::uint32_t> words;
    const auto registers = [&](std::uint32_t first, std::span<const std::uint32_t> values) {
        words.push_back(0xc0007600u | (static_cast<std::uint32_t>(values.size()) << 16u));
        words.push_back(first);
        words.insert(words.end(), values.begin(), values.end());
    };
    const std::array<std::uint32_t, 3> shape{Threads, 1, 1};
    registers(0x207, shape);
    const auto address = reinterpret_cast<std::uintptr_t>(userDataTable ? UserDataCaller.data() : Caller.data());
    const std::array<std::uint32_t, 2> program{static_cast<std::uint32_t>(address >> 8u), static_cast<std::uint32_t>(address >> 40u)};
    registers(0x20c, program);
    const std::array<std::uint32_t, 1> resource{8u << 1u};
    registers(0x213, resource);
    const auto output = reinterpret_cast<std::uintptr_t>(Output.data());
    constexpr std::uint64_t ps5FsTable = 0xfe0040000ull + GuestArena::GuestAddressOffset;
    const std::array<std::uint32_t, 8> data{userDataTable ? static_cast<std::uint32_t>(ps5FsTable) : 0u, userDataTable ? static_cast<std::uint32_t>(ps5FsTable >> 32u) : 0u, 0u, 0u, static_cast<std::uint32_t>(output), static_cast<std::uint32_t>((output >> 32u) & 0xffffu),
        static_cast<std::uint32_t>(sizeof(Output)), 0x31016facu};
    registers(0x240, data);
    words.insert(words.end(), {0xc0031500u, 1, 1, 1, 0x41u});
    return words;
}

std::string Dispatch(bool userDataTable = false) {
    Output.fill(Untouched);
    const auto words = Commands(userDataTable);
    Packet packet{const_cast<std::uint32_t*>(words.data()), static_cast<std::uint32_t>(words.size()), 0, {}};
    std::string failure;
    try {
        AgcDriver::Submit(&packet, 0);
        AgcDriverWaitIdle_nid_postfix();
    } catch (const std::exception& error) {
        failure = error.what();
    }
    AgcDriver::GuestMemory::FlushGpuWrites(reinterpret_cast<std::uintptr_t>(Output.data()), sizeof(Output));
    return failure;
}

void CheckTable() {
    const auto fsTable = reinterpret_cast<std::uintptr_t>(AgcDriverStaticTable_nid_postfix());
    const auto driverMemory = fsTable - FsTableOffset;
    AgcDriverWaitIdle_nid_postfix();
    Require(driverMemory % DriverMemoryBytes == 0u, "the AGC driver memory is not aligned to its 2 MiB allocation size");
    Require(AgcDriver::GuestMemory::Accessible(reinterpret_cast<const void*>(driverMemory), DriverMemoryBytes), "the full AGC driver memory is not mapped at its claimed guest address");
#ifdef __APPLE__
    Require(!GuestArena::GuestArenaOverlapsHostRegion_nid_no_patch(driverMemory, DriverMemoryBytes), "the AGC driver memory overlaps a host region");
#endif
    Require(AgcDriver::GuestMemory::Accessible(reinterpret_cast<const void*>(fsTable), 0x60u), "the FS table is not mapped within the AGC driver memory");
#ifdef __APPLE__
    constexpr auto previousAppleBase = 0xee0000000ull + GuestArena::GuestAddressOffset;
    Require(GuestArena::GuestArenaOverlapsHostRegion_nid_no_patch(previousAppleBase, DriverMemoryBytes), "the prior Apple base is no longer recognized as reserved by the guest arena");
    Require(driverMemory != previousAppleBase, "the AGC driver memory reused its reserved Apple base");
    Require(AgcDriver::DriverDetail::DriverMemoryBase() == driverMemory, "the published AGC driver base does not match its FS table pointer");
    Require(AgcDriver::DriverDetail::RetargetPs5DriverMemory(AgcDriver::DriverDetail::Ps5DriverMemoryBase + FsTableOffset) == fsTable, "the runtime PS5 FS table pointer did not relocate into the allocated guest range");
    Require(AgcDriver::DriverDetail::RetargetPs5DriverMemory(AgcDriver::DriverDetail::Ps5DriverMemoryBase, driverMemory) == driverMemory, "the PS5 AGC driver base did not relocate to the allocated guest address");
    Require(AgcDriver::DriverDetail::RetargetPs5DriverMemory(AgcDriver::DriverDetail::Ps5DriverMemoryBase + FsTableOffset, driverMemory) == fsTable, "the PS5 FS table pointer did not relocate into the allocated guest range");
    Require(AgcDriver::DriverDetail::RetargetPs5DriverMemory(AgcDriver::DriverDetail::Ps5DriverMemoryBase + DriverMemoryBytes - 1u, driverMemory) == driverMemory + DriverMemoryBytes - 1u, "the last byte of the PS5 AGC range did not relocate");
    Require(AgcDriver::DriverDetail::RetargetPs5DriverMemory(AgcDriver::DriverDetail::Ps5DriverMemoryBase - 1u, driverMemory) == AgcDriver::DriverDetail::Ps5DriverMemoryBase - 1u, "the address before the PS5 AGC range was changed");
    Require(AgcDriver::DriverDetail::RetargetPs5DriverMemory(AgcDriver::DriverDetail::Ps5DriverMemoryBase + DriverMemoryBytes, driverMemory) == AgcDriver::DriverDetail::Ps5DriverMemoryBase + DriverMemoryBytes, "the address after the PS5 AGC range was changed");
    constexpr std::uint32_t userDataBaseRegister = 4u;
    const std::array<std::uint32_t, 4> sourceUserData{
        0x13579bdfu,
        static_cast<std::uint32_t>(AgcDriver::DriverDetail::Ps5DriverMemoryBase + FsTableOffset),
        static_cast<std::uint32_t>((AgcDriver::DriverDetail::Ps5DriverMemoryBase + FsTableOffset) >> 32u),
        0x2468ace0u};
    const std::array<std::uint32_t, 1> pointerRegisters{userDataBaseRegister + 1u};
    const auto relocatedUserData = AgcDriver::DriverDetail::RetargetPs5DriverUserData(sourceUserData, userDataBaseRegister, pointerRegisters, driverMemory);
    const auto relocatedUserDataPointer = static_cast<std::uint64_t>(relocatedUserData[1]) | static_cast<std::uint64_t>(relocatedUserData[2]) << 32u;
    Require(relocatedUserDataPointer == fsTable, "the shader user-data FS table pointer did not relocate to the published table");
    Require(relocatedUserData[0] == sourceUserData[0] && relocatedUserData[3] == sourceUserData[3], "relocating a shader user-data pointer changed unrelated registers");
    Require(sourceUserData[1] == static_cast<std::uint32_t>(AgcDriver::DriverDetail::Ps5DriverMemoryBase + FsTableOffset), "relocating a shader user-data pointer modified the guest-owned register block");
    const std::array<std::uint32_t, 4> sourceDescriptor{0x13579bdfu, sourceUserData[1], 0xa5a50000u | sourceUserData[2], 0x2468ace0u};
    const std::array<std::uint32_t, 1> descriptorRegisters{userDataBaseRegister + 1u};
    const auto relocatedDescriptor = AgcDriver::DriverDetail::RetargetPs5DriverUserData(sourceDescriptor, userDataBaseRegister, {}, descriptorRegisters, driverMemory);
    const auto relocatedDescriptorBase = (static_cast<std::uint64_t>(relocatedDescriptor[1]) | static_cast<std::uint64_t>(relocatedDescriptor[2]) << 32u) & 0xffffffffffffull;
    Require(relocatedDescriptorBase == fsTable, "the shader user-data buffer descriptor did not relocate to the published table");
    Require((relocatedDescriptor[2] & 0xffff0000u) == (sourceDescriptor[2] & 0xffff0000u), "relocating a shader user-data buffer descriptor changed its upper descriptor flags");
    Require(sourceDescriptor[1] == sourceUserData[1] && sourceDescriptor[2] == (0xa5a50000u | sourceUserData[2]), "relocating a shader user-data buffer descriptor modified the guest-owned descriptor");
    bool rejectedOutOfRangePointer = false;
    try {
        const std::array<std::uint32_t, 1> invalidPointerRegisters{userDataBaseRegister + 3u};
        static_cast<void>(AgcDriver::DriverDetail::RetargetPs5DriverUserData(sourceUserData, userDataBaseRegister, invalidPointerRegisters, {}, driverMemory));
    } catch (const std::logic_error&) {
        rejectedOutOfRangePointer = true;
    }
    Require(rejectedOutOfRangePointer, "the shader user-data relocation accepted a pointer outside the register block");
#endif
    std::array<std::uint64_t, 12> slots{};
    std::memcpy(slots.data(), reinterpret_cast<const void*>(fsTable), sizeof(slots));
    const auto records = slots[0] & 0xffffffffffffull;
    Require(slots[0] >> 48u == 16u, "FS table slot 0 does not have a stride of 16");
    Require(slots[1] == 0x0000520400000008ull, "FS table slot 0 does not describe eight records with dword3 0x5204");
    for (std::size_t slot = 2; slot < slots.size(); ++slot) Require(slots[slot] == 0u, "an FS table slot other than the first is not zero");
    Require(records % 16u == 0u && AgcDriver::GuestMemory::Accessible(reinterpret_cast<const void*>(records), 128u), "the FS table records are not readable");
    std::array<std::uint64_t, 16> table{};
    std::memcpy(table.data(), reinterpret_cast<const void*>(records), sizeof(table));
    for (std::size_t record = 0; record < 8u; ++record) {
        Require(table[record * 2u] != 0u && table[record * 2u] == table[2u] && table[record * 2u + 1u] == 0u, "an FS table record does not hold the routine and a zero");
    }
    std::array<std::uint32_t, 2> routine{};
    Require(AgcDriver::GuestMemory::Accessible(reinterpret_cast<const void*>(table[2]), sizeof(routine)), "the FS routine is not readable");
    std::memcpy(routine.data(), reinterpret_cast<const void*>(table[2]), sizeof(routine));
    Require(routine[0] == 0xbe80200eu, "the FS routine does not start with s_setpc_b64 s[14:15]");
#ifndef _WIN32
    if (GuestWriteWatch::GuestWriteWatchAvailable_nid_postfix()) Require(AgcDriver::GuestMemory::Watched(driverMemory, DriverMemoryBytes), "the AGC driver memory is not write-watched, so a refused import copies it on every address-based build");
#endif
}

}

int main() {
#ifdef ANYPS5_ENABLE_ASAN
    std::puts("skipped: the shader calls through the FS table at the PS5's fixed 0xfe0040000, which an ANYPS5_ENABLE_ASAN build cannot map");
    return VulkanTestSkipped;
#endif
    try {
        {
            const auto device = OpenVulkanTestDevice();
            if (!device) return VulkanTestSkipped;
        }
        CheckTable();
        const auto failure = Dispatch();
        Require(failure.find("not statically resolvable") == std::string::npos, "the call through the FS table did not link: " + failure);
        Require(failure.empty(), "the dispatch failed: " + failure);
        for (std::uint32_t lane = 0; lane < Threads; ++lane) {
            Require(Output[lane] == Marker, "lane " + std::to_string(lane) + " is " + std::to_string(Output[lane]) + " after the call through the FS table, expected " + std::to_string(Marker));
        }
        const auto userDataFailure = Dispatch(true);
        Require(userDataFailure.find("not statically resolvable") == std::string::npos, "the user-data FS table pointer did not link: " + userDataFailure);
        Require(userDataFailure.empty(), "the dispatch through the user-data FS table pointer failed: " + userDataFailure);
        for (std::uint32_t lane = 0; lane < Threads; ++lane) {
            Require(Output[lane] == Marker, "lane " + std::to_string(lane) + " is " + std::to_string(Output[lane]) + " after the user-data table call, expected " + std::to_string(Marker));
        }
        AgcDriverShutdown_nid_postfix();
        std::puts("compute FS table call tests passed");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        try {
            AgcDriverShutdown_nid_postfix();
        } catch (const std::exception&) {
        }
        return 1;
    }
}
