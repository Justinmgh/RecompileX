#ifndef RX_IOS_SELF_UNWRAP_HPP
#define RX_IOS_SELF_UNWRAP_HPP

#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace RxConvert {

class SelfRefused : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::vector<std::uint8_t> UnwrapSelf(std::span<const std::uint8_t> data, const std::string& name, std::string* verbose = nullptr);

}

#endif
