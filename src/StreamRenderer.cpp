#include "catai/StreamRenderer.hpp"
#include "catai/TerminalStyle.hpp"
#include <cctype>
#include <unordered_set>
namespace catai {
void ThinkSplitter::feed(std::string_view s){
    if(!thinking_){if(sink_)sink_(false,s);return;}
    pending_+=s; constexpr std::string_view tag="</think>";
    auto pos=pending_.find(tag);
    if(pos!=std::string::npos){if(sink_){sink_(true,std::string_view(pending_).substr(0,pos));sink_(false,std::string_view(pending_).substr(pos+tag.size()));}pending_.clear();thinking_=false;return;}
    size_t keep=0; for(size_t n=1;n<tag.size()&&n<=pending_.size();++n)if(std::string_view(pending_).substr(pending_.size()-n)==tag.substr(0,n))keep=n;
    if(pending_.size()>keep){if(sink_)sink_(true,std::string_view(pending_).substr(0,pending_.size()-keep));pending_.erase(0,pending_.size()-keep);}
}
void ThinkSplitter::finish(){if(sink_&&!pending_.empty())sink_(thinking_,pending_);pending_.clear();}
std::string highlight_code(std::string_view raw,bool color){
    auto s=safe_text(raw); if(!color)return s; std::string out;
    static const std::unordered_set<std::string> keywords={"if","else","for","while","return","class","struct","public","private","protected","const","constexpr","template","typename","using","namespace","auto","static","void","int","float","double","bool","char","long","unsigned","include","fn","let","mut","impl","pub","use","match","trait","def","import","from","as","with","yield","async","await","None","True","False","try","catch","except","raise","new","delete","break","continue","self","enum","in","and","or","not"};
    for(size_t i=0;i<s.size();){size_t j=i+1;unsigned char ch=s[i];
        if(s.compare(i,2,"//")==0 || ch=='#'){out+=style(std::string_view(s).substr(i),Tone::Grey,true);break;}
        if(ch=='\''||ch=='\"'){while(j<s.size()){if(s[j]=='\\'&&j+1<s.size()){j+=2;continue;}if(s[j++]==ch)break;}out+=style(std::string_view(s).substr(i,j-i),Tone::Green,true);}
        else if(std::isdigit(ch)){while(j<s.size()&&(std::isalnum(static_cast<unsigned char>(s[j]))||s[j]=='.'))++j;out+=style(std::string_view(s).substr(i,j-i),Tone::Orange,true);}
        else if(std::isalpha(ch)||ch=='_'){while(j<s.size()&&(std::isalnum(static_cast<unsigned char>(s[j]))||s[j]=='_'))++j;auto word=s.substr(i,j-i);size_t k=j;while(k<s.size()&&s[k]==' ')++k;out+=keywords.contains(word)?style(word,Tone::Purple,true):(k<s.size()&&s[k]=='('?style(word,Tone::Yellow,true):word);}
        else out+=s[i];
        i=j;
    }return out;
}
void StreamRenderer::line(std::string_view s){
    if(thinking_){if(show_)out_<<style(s,Tone::Grey,color_);}
    else if(s.starts_with("```")){code_=!code_;out_<<style(s,Tone::Blue,color_);}
    else out_<<(code_?highlight_code(s,color_):safe_text(s));
}
namespace {
size_t complete_utf8_prefix(std::string_view s){
    if(s.empty())return 0;
    size_t i=s.size()-1;
    while(i>0&&(static_cast<unsigned char>(s[i])&0xC0)==0x80)--i;
    unsigned char c=s[i];size_t n=c>=0xC2&&c<=0xDF?2:c>=0xE0&&c<=0xEF?3:c>=0xF0&&c<=0xF4?4:1;
    return s.size()-i<n?i:s.size();
}
}
void StreamRenderer::feed(bool thinking,std::string_view s){
    if(!started_||thinking!=thinking_){
        if(started_){if(!pending_.empty()){line(pending_);pending_.clear();}if(partial_||!thinking_||show_)out_<<'\n';}
        thinking_=thinking;started_=true;partial_=false;
        if(!thinking||show_)out_<<style(thinking?"Reasoning (model-generated, may contain errors)":"CatAI — Model response (unverified)",thinking?Tone::Grey:Tone::Blue,color_)<<'\n';
    }
    if(thinking&&!show_)return;
    pending_+=s;
    size_t pos;
    while((pos=pending_.find('\n'))!=std::string::npos){
        auto v=std::string_view(pending_).substr(0,pos);
        if(partial_&&!thinking_)out_<<safe_text(v);else line(v);
        out_<<'\n';pending_.erase(0,pos+1);partial_=false;
    }
    // Stream prose immediately; only fenced code lines need lexical buffering.
    constexpr std::string_view fence="```";
    bool fence_possible=!partial_&&(fence.starts_with(pending_)||pending_.starts_with(fence));
    if(thinking_||(!code_&&!fence_possible)||pending_.size()>4096){
        const auto n=complete_utf8_prefix(pending_);
        if(n){auto v=std::string_view(pending_).substr(0,n);if(thinking_)out_<<style(v,Tone::Grey,color_);else if(code_)out_<<highlight_code(v,color_);else out_<<safe_text(v);pending_.erase(0,n);partial_=true;}
    }
    out_.flush();
}
void StreamRenderer::finish(){if(!pending_.empty()){if(partial_&&!thinking_)out_<<safe_text(pending_);else line(pending_);pending_.clear();partial_=true;}if(partial_)out_<<'\n';partial_=false;out_.flush();}
}
