#include "catai/TerminalStyle.hpp"
namespace catai {
std::string safe_text(std::string_view text){
    std::string out;
    for(size_t i=0;i<text.size();){unsigned char c=text[i];
        if(c<128){if(c=='\n'||c=='\t'||(c>=32&&c!=127))out+=static_cast<char>(c);++i;continue;}
        size_t n=c>=0xC2&&c<=0xDF?2:c>=0xE0&&c<=0xEF?3:c>=0xF0&&c<=0xF4?4:0;
        if(!n||i+n>text.size()){++i;continue;}
        unsigned cp=c&((1u<<(7-n))-1);bool valid=true;
        for(size_t j=1;j<n;++j){unsigned char d=text[i+j];if((d&0xC0)!=0x80){valid=false;break;}cp=(cp<<6)|(d&63);}
        if(!valid||cp<(n==2?0x80u:n==3?0x800u:0x10000u)||cp>0x10FFFF||(cp>=0xD800&&cp<=0xDFFF)){++i;continue;}
        if(!(cp>=0x80&&cp<=0x9F)&&!(cp>=0x202A&&cp<=0x202E)&&!(cp>=0x2066&&cp<=0x2069))out.append(text.substr(i,n));
        i+=n;
    }return out;
}
std::string style(std::string_view text,Tone tone,bool enabled){auto s=safe_text(text);if(!enabled)return s;const char* codes[]={"94","96","95","92","93","38;5;208","91","90"};return "\033["+std::string(codes[static_cast<unsigned>(tone)])+"m"+s+"\033[0m";}
}
