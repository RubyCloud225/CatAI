#pragma once
#include <string>
#include <string_view>
namespace catai {
enum class Tone { Blue, Cyan, Purple, Green, Yellow, Orange, Red, Grey };
std::string style(std::string_view text,Tone tone,bool enabled);
std::string safe_text(std::string_view text);
}
