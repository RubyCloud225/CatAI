#include "catai/ReasoningProgress.hpp"
#include <string>
#include <iostream>
#define CHECK(x) do {if(!(x)){std::cerr<<"failed: " #x "\n";return 1;}}while(false)
int main(){
    catai::ReasoningProgress p;
    std::string window;
    for(int i=0;i<40;++i)window+="word"+std::to_string(i)+" ";
    p.feed(window);CHECK(p.windows()==1&&p.alerts()==0);
    p.feed(window);CHECK(p.similarity()==100&&p.alerts()==0);
    p.feed(window);CHECK(p.alerts()==1);
    catai::ReasoningProgress chunked;
    for(char c:window+window+window)chunked.feed(std::string_view(&c,1));
    CHECK(chunked.alerts()==1&&chunked.similarity()==100);
    catai::ReasoningProgress novel;
    for(int i=0;i<160;++i)novel.feed("unique"+std::to_string(i)+" ");
    CHECK(novel.windows()==4&&novel.alerts()==0&&novel.similarity()==0);
    catai::ReasoningProgress short_text;short_text.feed("one two three ");CHECK(short_text.windows()==0);
    catai::ReasoningProgress partial;
    partial.feed(window);partial.feed(window);partial.feed(window.substr(0,10));CHECK(partial.alerts()==0);
    return 0;
}
