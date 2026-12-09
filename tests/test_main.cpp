#include "cli.hpp"
#include "converter.hpp"

#include <format>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <json.hpp>

namespace {
int checks = 0;

void check(bool condition, const std::string& message) {
    ++checks;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void accepts(const std::string& input, const std::string& expected) {
    const auto actual = nlohmann::json::parse(config8::convert(input));
    check(actual == nlohmann::json::parse(expected), "Unexpected JSON: " + input);
}

void rejects(const std::string& input) {
    try {
        config8::convert(input);
    } catch (const std::runtime_error&) {
        check(true, "");
        return;
    }
    check(false, "Accepted invalid input: " + input);
}

void test_literals() {
    accepts("[]", "[]");
    accepts("[1.; 2.5; []]", "[1, 2.5, []]");
    accepts(R"([@"текст"; [0.; [@""]]])", R"(["текст", [0, [""]]])");
    accepts(R"(@"  spaces  ")", R"("  spaces  ")");
    accepts(R"(@"C:\temp\file")", R"("C:\\temp\\file")");
    accepts("@\"line\n\tend\"", R"("line\n\tend")");
    accepts("\\ first\r\n[1.; \\ middle\n2.]\\ end", "[1, 2]");
    accepts("/# before #/[1./# after #/; /# multi\nline #/2.]", "[1, 2]");
    accepts(R"(@"\ /# literal #/")", R"("\\ /# literal #/")");
    for (const auto& source : {"[1.;]", "[;1.]", "[1. 2.]", "[1.,2.]", "[1.", "1.]",
                              "@\"open", "\"text\"", "[[];]", "/# open", "\\ only comment"}) {
        rejects(source);
    }
    rejects(std::string(200, '[') + "0." + std::string(200, ']'));
    rejects(std::string("@\"") + static_cast<char>(0xff) + "\"");
}

void test_cli() {
    std::ostringstream output;
    std::ostringstream errors;
    check(config8::run({"--help"}, output, errors) == 0, "Help status");
    check(output.str().find("--input") != std::string::npos && errors.str().empty(), "Help output");
    for (const auto& args : std::vector<std::vector<std::string>>{
             {}, {"--input"}, {"--bad", "x"}, {"-i", "x", "y"}, {"-i", "missing-file.cfg"}}) {
        output.str("");
        errors.str("");
        check(config8::run(args, output, errors) != 0, "CLI error status");
        check(output.str().empty() && !errors.str().empty(), "CLI error streams");
    }
}
}

int main() {
    try {
        accepts("0.", "0.0");
        accepts("12.50", "12.5");
        accepts(" \n 001.25 \t", "1.25");
        for (const auto& source : {"", "12", "-1.0", "+1.0", ".5", "1.2e3", "1.0 tail"}) {
            rejects(source);
        }
        rejects(std::string(400, '9') + ".0");
        test_literals();
        test_cli();
        std::cout << std::format("Passed: {} checks\n", checks);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << std::format("FAIL: {}\n", error.what());
        return 1;
    }
}
