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

class Evaluator {
public:
    Json document(const Node& root) {
        for (const auto& node : root->nodes) {
            if (node->name != "Definition") {
                return value(node);
            }
            const auto name = std::string(node->nodes.at(0)->token);
            if (constants.contains(name)) {
                fail(node, "Duplicate constant: " + name);
            }
            constants[name] = value(node->nodes.at(1));
        }
        return constants;
    }

private:
    Json constants = Json::object();

    Json value(const Node& node) {
        if (node->name == "Number" || node->name == "ExprNumber") {
            return number(node);
        }
        if (node->name == "String") {
            return std::string(node->token.substr(2, node->token.size() - 3));
        }
        if (node->name == "Array") {
            auto values = Json::array();
            for (const auto& item : node->nodes) {
                values.push_back(value(item));
            }
            return values;
        }
        if (node->name == "Expression") {
            return expression(node);
        }
        if (node->name == "Name") {
            const auto name = std::string(node->token);
            if (!constants.contains(name)) {
                fail(node, "Unknown constant: " + name);
            }
            return constants.at(name);
        }
        return value(node->nodes.at(0));
    }

    void operation(const Node& node, std::vector<Json>& stack) {
        if (stack.size() < 2) {
            fail(node, "Operation requires two operands");
        }
        const auto right = stack.back();
        stack.pop_back();
        const auto left = stack.back();
        stack.pop_back();
        if (!left.is_number() || !right.is_number()) {
            fail(node, "Operation requires numbers");
        }
        const auto a = left.get<double>();
        const auto b = right.get<double>();
        double result = 0;
        if (node->token == "+") {
            result = a + b;
        } else if (node->token == "-") {
            result = a - b;
        } else {
            result = std::pow(a, b);
        }
        if (!std::isfinite(result)) {
            fail(node, "Non-finite arithmetic result");
        }
        stack.push_back(result);
    }

    Json expression(const Node& node) {
        std::vector<Json> stack;
        for (const auto& term : node->nodes) {
            const auto& item = term->nodes.at(0);
            const bool bare_pow = item->name == "Name" && item->token == "pow" && !constants.contains("pow");
            if (item->name == "Operator" || bare_pow) {
                operation(item, stack);
            } else {
                stack.push_back(value(item));
            }
        }
        if (stack.size() != 1) {
            fail(node, "Expression must leave exactly one value");
        }
        return stack.back();
    }
};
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
        return Evaluator{}.document(tree).dump(2);
    } catch (const Json::exception& exception) {
        throw std::runtime_error(exception.what());
    }
}
}
