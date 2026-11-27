#pragma once
#include <string_view>
namespace catai {
inline constexpr char patch_grammar[] = R"gbnf(root ::= ws "{" ws "\"replacement\"" ws ":" ws string ws "," ws "\"explanation\"" ws ":" ws string ws "}"
string ::= "\"" char* "\""
char ::= [^"\\\x00-\x1F] | "\\" escape
escape ::= ["\\/bfnrt] | "u" hex hex hex hex
hex ::= [0-9a-fA-F]
ws ::= [ \t\n\r]*
)gbnf";
inline bool safe_patch_transition(std::string_view output) noexcept {
    const auto end=output.find("</think>");
    return end!=std::string_view::npos && output.substr(end+8).find_first_not_of(" \t\r\n")==std::string_view::npos;
}
}
