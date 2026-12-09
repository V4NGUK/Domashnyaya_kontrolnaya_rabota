#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace config8 {
int run(const std::vector<std::string>& arguments, std::ostream& output, std::ostream& errors);
}
