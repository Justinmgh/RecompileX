#include "SelfUnwrap.hpp"
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <string>
#include <system_error>
#include <vector>

namespace {

class OsError : public std::runtime_error {
public:
    OsError(int code, const std::string& path)
        : std::runtime_error("[Errno " + std::to_string(code) + "] " + std::strerror(code) + ": " + Quote(path)) {}

    static std::string Quote(const std::string& text) {
        const bool doubled = text.find('\'') != std::string::npos && text.find('"') == std::string::npos;
        const char quote = doubled ? '"' : '\'';
        std::string quoted(1, quote);
        for (const auto character : text) {
            if (character == '\\' || character == quote) quoted += '\\';
            quoted += character;
        }
        return quoted + quote;
    }
};

std::vector<std::uint8_t> ReadInput(const std::string& path) {
    std::error_code error;
    if (std::filesystem::is_directory(path, error)) throw OsError(EISDIR, path);
    std::ifstream file(path, std::ios::binary);
    if (!file) throw OsError(errno ? errno : ENOENT, path);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file), {});
}

bool Aliases(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::error_code error;
    const auto left = std::filesystem::weakly_canonical(input, error);
    if (error) return false;
    const auto right = std::filesystem::weakly_canonical(output, error);
    if (!error && left == right) return true;
    return std::filesystem::exists(output, error) && std::filesystem::equivalent(input, output, error) && !error;
}

void Write(const std::filesystem::path& destination, const std::vector<std::uint8_t>& bytes) {
    const auto absolute = std::filesystem::weakly_canonical(destination);
    const auto parent = absolute.parent_path();
    std::error_code error;
    std::filesystem::create_directories(parent, error);
    if (error) throw OsError(error.value(), parent.string());
    std::random_device random;
    std::string token;
    for (int index = 0; index < 32; ++index) token += "0123456789abcdef"[random() % 16];
    const auto temporary = parent / (".unwrap-self-" + token);
    if (std::filesystem::exists(temporary)) throw OsError(EEXIST, temporary.string());
    try {
        {
            std::ofstream file(temporary, std::ios::binary);
            if (!file) throw OsError(errno ? errno : EACCES, temporary.string());
            file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            if (!file.flush()) throw OsError(EIO, temporary.string());
        }
        if (std::filesystem::exists(absolute)) std::filesystem::permissions(temporary, std::filesystem::status(absolute).permissions());
        std::filesystem::rename(temporary, absolute);
    } catch (...) {
        std::filesystem::remove(temporary, error);
        throw;
    }
}

}

int main(int argc, char** argv) {
    std::vector<std::string> positional;
    bool verbose = false;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--verbose") verbose = true;
        else if (!argument.empty() && argument[0] == '-' && argument != "-") {
            std::cerr << "usage: unwrap_self [-h] [--verbose] input output\nunwrap_self: error: unrecognized arguments: " << argument << "\n";
            return 2;
        } else positional.push_back(argument);
    }
    if (positional.size() != 2) {
        std::cerr << "usage: unwrap_self [-h] [--verbose] input output\nunwrap_self: error: expected an input and an output\n";
        return 2;
    }
    const auto& input = positional[0];
    const auto& output = positional[1];
    try {
        if (Aliases(input, output)) throw RxConvert::SelfRefused("output aliases the input container");
        const auto data = ReadInput(input);
        std::string report;
        const auto result = RxConvert::UnwrapSelf(data, std::filesystem::path(input).filename().string(), verbose ? &report : nullptr);
        std::cout << report;
        Write(output, result);
        std::cout << "wrote " << output << ", " << result.size() << " bytes\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << input << ": " << error.what() << "\n";
        return 2;
    }
}
