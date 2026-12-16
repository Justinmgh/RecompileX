#ifndef RX_IOS_PROBE_HPP
#define RX_IOS_PROBE_HPP

#include <cstdint>
#include <span>
#include <string>
#include <vector>

std::vector<std::uint8_t> BuildProbe(std::uint16_t challenge);
std::uint32_t InterpretProbe(std::span<const std::uint8_t> image);
std::string Sha256Hex(std::span<const std::uint8_t> bytes);
std::string SignatureSummary(std::span<const std::uint8_t> image, bool generated);

#endif
