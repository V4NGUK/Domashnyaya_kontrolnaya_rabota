#include "converter.hpp"
#include "grammar.hpp"

#include <charconv>
#include <cmath>
#include <format>
#include <stdexcept>

#include <json.hpp>
#include <peglib.h>

namespace config8 {
namespace {
using Json = nlohmann::json;
using Node = std::shared_ptr<peg::Ast>;

[[noreturn]] void fail(const Node& node, const std::string& message) {
    throw std::runtime_error(std::format("{}:{}: {}", node->line, node->column, message));
}

double number(const Node& node) {
    const auto token = node->token;
    double value = 0;
    const auto end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(value)) {
        fail(node, "Number is out of range");
    }
    return value;
}

Json evaluate(const Node& node) {
    if (node->name == "Number") {
        return number(node);
    }
    if (node->name == "String") {
        return std::string(node->token.substr(2, node->token.size() - 3));
    }
    if (node->name == "Array") {
        auto values = Json::array();
        for (const auto& item : node->nodes) {
            values.push_back(evaluate(item));
        }
        return values;
    }
    return evaluate(node->nodes.at(0));
}
}

std::string convert(std::string_view source) {
    peg::parser parser(grammar);
    std::string error;
    parser.set_logger([&](size_t line, size_t column, const std::string& message) {
        error = std::format("{}:{}: {}", line, column, message);
    });
    parser.set_max_depth(128);
    parser.enable_ast();
    Node tree;
    if (!parser.parse(source, tree)) {
        throw std::runtime_error(error.empty() ? "Invalid input or nesting too deep" : error);
    }
    try {
        return evaluate(tree).dump(2);
    } catch (const Json::exception& exception) {
        throw std::runtime_error(exception.what());
    }
}
}
