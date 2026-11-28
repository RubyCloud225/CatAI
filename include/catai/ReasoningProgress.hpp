#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <string_view>
namespace catai {
// Bounded lexical proxy, not semantic correctness.
class ReasoningProgress {
    static constexpr std::size_t N=40,H=4;
    using Window=std::array<std::uint64_t,N-1>;
    std::array<Window,H> history_{};
    Window current_{};
    std::uint64_t word_=14695981039346656037ULL,previous_=0;
    std::size_t words_=0,used_=0,next_=0;
    bool in_word_=false;
    int consecutive_=0,windows_=0,alerts_=0,similarity_=0;
    static bool letter(unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';}
    void end_word(){
        if(!in_word_)return;
        if(words_)current_[words_-1]=previous_^(word_+0x9e3779b97f4a7c15ULL+(previous_<<6)+(previous_>>2));
        previous_=word_;word_=14695981039346656037ULL;in_word_=false;
        if(++words_!=N)return;
        int best=0;
        for(std::size_t h=0;h<used_;++h){
            std::array<bool,N-1> matched{};int hits=0;
            for(auto v:current_)for(std::size_t j=0;j<N-1;++j)
                if(!matched[j]&&v==history_[h][j]){matched[j]=true;++hits;break;}
            best=std::max(best,100*hits/static_cast<int>(N-1));
        }
        similarity_=std::max(similarity_,best);++windows_;
        if(best>=60){if(++consecutive_==2)++alerts_;}else consecutive_=0;
        history_[next_]=current_;next_=(next_+1)%H;used_=std::min(H,used_+1);words_=0;
    }
public:
    void feed(std::string_view text){
        for(unsigned char c:text){if(!letter(c)){end_word();continue;}
            if(c>='A'&&c<='Z')c=static_cast<unsigned char>(c+32);
            word_^=c;word_*=1099511628211ULL;in_word_=true;
        }
    }
    int windows()const{return windows_;}
    int alerts()const{return alerts_;}
    int similarity()const{return similarity_;}
};
}
