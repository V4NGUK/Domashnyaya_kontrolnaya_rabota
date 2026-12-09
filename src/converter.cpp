#include "converter.hpp"

#include <charconv>
#include <cmath>
#include <format>
#include <stdexcept>

#include <json.hpp>
#include <peglib.h>

namespace config8 {
std::string convert(std::string_view source) {
    peg::parser parser(R"(
        Document <- Number
        Number <- < [0-9]+ '.' [0-9]* >
        %whitespace <- [ \t\r\n]*
    )");
    std::string error;
    parser.set_logger([&](size_t line, size_t column, const std::string& message) {
        error = std::format("{}:{}: {}", line, column, message);
    });
    parser.enable_ast();
    std::shared_ptr<peg::Ast> tree;
    if (!parser.parse(source, tree)) {
        throw std::runtime_error(error.empty() ? "Invalid input" : error);
    }
    const auto token = tree->nodes.at(0)->token;
    double value = 0;
    const auto result = std::from_chars(token.data(), token.data() + token.size(), value);
    if (result.ec != std::errc{} || !std::isfinite(value)) {
        throw std::runtime_error("Number is out of range");
    }
    return nlohmann::json(value).dump(2);
}
}
