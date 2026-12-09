#include "cli.hpp"
#include "converter.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace config8 {
namespace {
std::string read_input(const std::string& path) {
    std::ifstream input(std::filesystem::path(path), std::ios::binary | std::ios::ate);
    if (!input) {
        throw std::runtime_error("Cannot open input file");
    }
    const auto size = input.tellg();
    constexpr std::streamoff max_size = 1024 * 1024;
    if (size < 0 || size > max_size) {
        throw std::runtime_error("Input must be at most 1 MiB");
    }
    std::string source(static_cast<size_t>(size), '\0');
    input.seekg(0);
    if (!input.read(source.data(), static_cast<std::streamsize>(size))) {
        throw std::runtime_error("Cannot read input file");
    }
    if (source.starts_with("\xEF\xBB\xBF")) {
        source.erase(0, 3);
    }
    return source;
}
}

int run(const std::vector<std::string>& arguments, std::ostream& output, std::ostream& errors) {
    if (arguments == std::vector<std::string>{"--help"} || arguments == std::vector<std::string>{"-h"}) {
        output << "Usage: config8 --input FILE\n";
        return 0;
    }
    if (arguments.size() != 2 || (arguments[0] != "--input" && arguments[0] != "-i")) {
        errors << "Usage: config8 --input FILE\n";
        return 2;
    }
    try {
        const auto json = convert(read_input(arguments[1]));
        output << std::format("{}\n", json);
        if (!output) {
            throw std::runtime_error("Cannot write output");
        }
        return 0;
    } catch (const std::exception& error) {
        errors << std::format("Error: {}\n", error.what());
        return 1;
    }
}
}
