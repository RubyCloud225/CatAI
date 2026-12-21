#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace catai::desktop::chat {

// Split only top-level Markdown fences. Preserve code bytes exactly including
// whitespace/newlines, and recognise unfinished fences during token streaming.
struct Block {
    bool code=false;
    std::string language, text;
};

inline std::vector<Block> blocks(std::string_view source) {
    std::vector<Block> out;
    Block current;
    char delimiter=0;
    std::size_t fenceLength=0;
    const auto flush=[&] {
        if(current.code || !current.text.empty()) out.push_back(std::move(current));
        current=Block{};
    };
    for(std::size_t pos=0;pos<source.size();) {
        const auto nl=source.find('\n',pos);
        const auto end=nl==std::string_view::npos?source.size():nl+1;
        const auto raw=source.substr(pos,end-pos);
        auto line=raw;
        if(!line.empty() && line.back()=='\n') line.remove_suffix(1);
        if(!line.empty() && line.back()=='\r') line.remove_suffix(1);
        std::size_t indent=0;
        while(indent<line.size() && indent<4 && line[indent]==' ') ++indent;
        auto rest=line.substr(indent);
        std::size_t count=0;
        const char ch=rest.empty()?0:rest.front();
        if(indent<=3 && (ch=='`' || ch=='~'))
            while(count<rest.size() && rest[count]==ch) ++count;
        const auto tail=rest.substr(count);
        const bool onlySpace=tail.find_first_not_of(" \t")==std::string_view::npos;
        if(!current.code && count>=3 &&
           (ch!='`' || tail.find('`')==std::string_view::npos)) {
            flush();
            current.code=true; delimiter=ch; fenceLength=count;
            auto info=tail;
            const auto first=info.find_first_not_of(" \t");
            if(first!=std::string_view::npos) {
                info.remove_prefix(first);
                current.language=std::string(info.substr(0,info.find_first_of(" \t")));
            }
        } else if(current.code && ch==delimiter && count>=fenceLength && onlySpace) {
            flush(); delimiter=0; fenceLength=0;
        } else {
            current.text.append(raw);
        }
        pos=end;
    }
    flush();
    return out;
}

} // namespace catai::desktop::chat
