#include "catai/TerminalStyle.hpp"
namespace catai {
std::string safe_text(std::string_view text){std::string out;for(unsigned char c:text){if(c=='\n'||c=='\t'||(c>=32&&c!=127))out+=static_cast<char>(c);}return out;}
std::string style(std::string_view text,Tone tone,bool enabled){auto s=safe_text(text);if(!enabled)return s;const char* codes[]={"94","96","95","92","93","38;5;208","91","90"};return "\033["+std::string(codes[static_cast<unsigned>(tone)])+"m"+s+"\033[0m";}
}
