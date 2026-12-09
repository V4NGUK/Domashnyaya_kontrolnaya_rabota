#include "cli.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    return config8::run({argv + 1, argv + argc}, std::cout, std::cerr);
}
