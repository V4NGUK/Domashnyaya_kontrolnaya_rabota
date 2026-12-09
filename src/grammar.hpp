#pragma once

#include <string_view>

namespace config8 {
inline constexpr std::string_view grammar = R"PEG(
    Document <- Value
    Value <- Number / String / Array
    Number <- < [0-9]+ '.' [0-9]* >
    String <- < '@"' (!'"' .)* '"' >
    Array <- '[' (Value (';' Value)*)? ']'
    %whitespace <- ([ \t\r\n] / LineComment / BlockComment)*
    LineComment <- '\\' [^\r\n]*
    BlockComment <- '/#' (!'#/' .)* '#/'
)PEG";
}
