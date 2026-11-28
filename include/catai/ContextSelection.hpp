#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
#include <iterator>
namespace catai {
struct ContextSelection { std::string text; size_t selected=0, duplicates=0, available=0; bool matched=false; };
inline std::vector<std::string> context_terms(std::string_view text) {
    std::vector<std::string> out; std::string word; bool overflow=false;
    auto flush=[&]{if(!overflow&&word.size()>=3&&out.size()<128&&std::find(out.begin(),out.end(),word)==out.end())out.push_back(word);word.clear();overflow=false;};
    for(unsigned char c:text.substr(0,8192)){
        if(c>='A'&&c<='Z')c=static_cast<unsigned char>(c-'A'+'a');
        if((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'){if(word.size()<64)word+=static_cast<char>(c);else overflow=true;}else flush();
    }flush();return out;
}
// Only existing operator-authorised excerpts; no filesystem access.
inline ContextSelection select_context(const std::vector<std::string>& excerpts,std::string_view request,size_t allowance){
    ContextSelection r;r.available=excerpts.size();allowance=std::min<size_t>(4096,allowance);auto terms=context_terms(request);
    static constexpr std::string_view stop[]={"the","and","for","with","what","how","why","this","that","from","are","can","you","please","explain","using","only","source","code","file","selected","does","which","about","function","class","return"};
    terms.erase(std::remove_if(terms.begin(),terms.end(),[&](const auto& t){return std::find(std::begin(stop),std::end(stop),t)!=std::end(stop);}),terms.end());
    struct Ranked{size_t index;int score;};std::vector<Ranked> ranked;
    for(size_t i=excerpts.size()>4?excerpts.size()-4:0;i<excerpts.size();++i){
        const auto& e=excerpts[i];if(std::find(excerpts.begin()+i+1,excerpts.end(),e)!=excerpts.end()){++r.duplicates;continue;}
        auto split=e.find('\n');auto label=context_terms(std::string_view(e).substr(0,split));auto body=context_terms(split==std::string::npos?std::string_view{}:std::string_view(e).substr(split+1));int score=0;
        for(const auto& t:terms){if(std::find(label.begin(),label.end(),t)!=label.end())score+=4;if(std::find(body.begin(),body.end(),t)!=body.end())score+=1;}
        r.matched|=score>0;ranked.push_back({i,score});
    }
    std::sort(ranked.begin(),ranked.end(),[](auto a,auto b){return a.score!=b.score?a.score>b.score:a.index>b.index;});
    // Whole excerpts only; retain possible dependencies when space permits.
    for(auto item:ranked){const auto& e=excerpts[item.index];if(e.size()>allowance-r.text.size())continue;r.text+=e;++r.selected;}
    return r;
}
}
