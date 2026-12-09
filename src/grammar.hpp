#pragma once

#include <string_view>

namespace config8 {
inline constexpr std::string_view grammar = R"PEG(
    Document <- Definition+ Value? / Value
    Definition <- 'def' Name '=' Value ';'
    Value <- Number / String / Array / Expression
    Number <- < [0-9]+ '.' [0-9]* >
    String <- < '@"' (!'"' .)* '"' >
    Array <- '[' (Value (';' Value)*)? ']'
    Expression <- '!(' Term+ ')'
    Term <- Expression / ExprNumber / String / Array / Operator / Name
    ExprNumber <- < [0-9]+ ('.' [0-9]*)? ![a-zA-Z0-9_.] >
    Operator <- < '+' / '-' / 'pow()' >
    Name <- < [a-z][a-z0-9_]* >
    %word <- [a-zA-Z_][a-zA-Z0-9_]*
    %whitespace <- ([ \t\r\n] / LineComment / BlockComment)*
    LineComment <- '\\' [^\r\n]*
    BlockComment <- '/#' (!'#/' .)* '#/'
)PEG";
}
