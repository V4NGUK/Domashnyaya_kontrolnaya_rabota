#include "cli.hpp"
#include "converter.hpp"

#include <format>
#include <iostream>
#include <random>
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
    std::string converted;
    try {
        converted = config8::convert(input);
    } catch (const std::exception& error) {
        throw std::runtime_error(std::format("Input {}: {}", input, error.what()));
    }
    const auto actual = nlohmann::json::parse(converted);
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

void test_constants() {
    accepts("def a = 1.;", R"({"a":1})");
    accepts("def a_2 = 2.; def b = !(a_2 1 +);", R"({"a_2":2,"b":3})");
    accepts("def a = 3.; !(a 1 +)", "4");
    accepts("!(10 3 -)", "7");
    accepts("!(3 10 -)", "-7");
    accepts("!(2 3 pow())", "8");
    accepts("!(2 3 pow)", "8");
    accepts("!(9 0.5 pow())", "3");
    accepts("!(2 !(0 3 -) pow())", "0.125");
    accepts("!(10 3 - 2 +)", "9");
    accepts("!(!(2 3 +) !(8 3 -) +)", "10");
    accepts("def s = @\"abc\"; def t = !(s);", R"({"s":"abc","t":"abc"})");
    accepts("def a = [1.; [2.]]; [!(a); !(1 2 +)]", "[[1,[2]],3]");
    accepts("def a = [!(1 2 +); [!(3 2 pow())]]; !(a)", "[3,[9]]");
    accepts("!([1.; @\"x\"])", R"([1,"x"])");
    accepts("!(@\"строка\")", R"("строка")");
    accepts("!(1 /# comment #/ 2 \\ comment\n+)", "3");
    accepts("def pow = 7.; !(pow)", "7");
    accepts("def def = 4.; !(def)", "4");
    for (const auto& source : {"def a = 1.", "def A = 1.;", "def _a = 1.;", "def a-b = 1.;",
                              "defx = 1.;", "def a = 1;", "def a = 1.; def a = 2.;",
                              "def a = !(a);", "def a = !(b); def b = 1.;", "!(missing)",
                              "!()", "!(1 2)", "!(1 +)", "!(+)", "!(1 2 *)", "!(1 2 /)",
                              "!(@\"x\" 2 +)", "!([] 2 -)", "!(2 @\"x\" pow())",
                              "!(2 1024 pow())", "!(!(0 1 -) 0.5 pow())", "!(0 !(0 1 -) pow())",
                              "!(1e2)", "!(1a)", "!(1.2.3)", "[1.] def a = 1.;", "def a = 1.; a"}) {
        rejects(source);
    }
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

void test_boundaries() {
    accepts("def a = 0.; def a1_ = 1.; !(a a1_ +)", "1");
    accepts("!(0002 003 +)", "5");
    accepts("!(0 0 pow())", "1");
    accepts("!(0.1 0.2 +)", "0.30000000000000004");
    accepts("[1.; /# empty #/ []]", "[1,[]]");
    accepts("/# #/1.\\", "1");
    accepts(R"(@" ; [] !(a) def x = 1.; ")", R"(" ; [] !(a) def x = 1.; ")");
    accepts(std::string("@\"a") + '\0' + "b\"", R"("a\u0000b")");
    accepts(std::string(10, '[') + "1." + std::string(10, ']'),
            std::string(10, '[') + "1" + std::string(10, ']'));
    accepts("def a = 1.;", R"({"a":1})");
    rejects("!(a)");
    const auto large = "1" + std::string(308, '0') + ".";
    rejects("!(" + large + " " + large + " +)");
    for (const auto& source : {"[1;;2.]", "[1.;2", "1.2.3", "1. 2.", "def a = []; trailing",
                              "def a = 1.; def b = !(a +);", "def a = [1.; def b = 2.;];",
                              "! (1)", "!(1", "!(2 3 pow() 4)", "!(2 3 pow() +)",
                              "def 1a = 1.;", "def aB = 1.;", "def имя = 1.;"}) {
        rejects(source);
    }
    rejects(std::string("1.") + '\0' + "2.");
    rejects("!(" + std::string(400, '9') + ")");
}

void test_generated() {
    std::mt19937 random(8);
    for (int i = 0; i < 100; ++i) {
        const auto a = random() % 1000;
        const auto b = random() % 1000;
        const auto c = random() % 1000;
        accepts(std::format("!({} {} + {} -)", a, b, c),
                std::to_string(static_cast<int>(a + b) - static_cast<int>(c)));
    }
    const std::string alphabet = "def ab_09.[];=!()+-@\"\\/# \r\n";
    for (int i = 0; i < 300; ++i) {
        std::string source;
        const auto length = 1 + random() % 80;
        for (size_t j = 0; j < length; ++j) {
            source += alphabet[random() % alphabet.size()];
        }
        std::string output;
        try {
            output = config8::convert(source);
        } catch (const std::runtime_error&) {
            check(true, "");
            continue;
        }
        check(nlohmann::json::accept(output), "Generated invalid JSON");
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
        test_constants();
        test_boundaries();
        test_generated();
        test_cli();
        std::cout << std::format("Passed: {} checks\n", checks);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << std::format("FAIL: {}\n", error.what());
        return 1;
    }
}
