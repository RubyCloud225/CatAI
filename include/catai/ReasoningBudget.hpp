#pragma once
#include "catai/Profile.hpp"
#include <array>
#include <algorithm>
namespace catai {
struct ReasoningMode { std::string_view name; int reasoning, answer, context; };
inline constexpr std::array<ReasoningMode,4> reasoning_modes{{
    {"direct",0,2048,4096},{"balanced",1024,4096,8192},
    {"deep",2048,4096,16384},{"research",4096,8192,32768}
}};
inline const ReasoningMode* find_reasoning(std::string_view name){for(const auto& m:reasoning_modes)if(m.name==name)return &m;return nullptr;}
inline void apply_reasoning(Profile& p,const ReasoningMode& m){p.reasoning_tokens=m.reasoning;p.answer_tokens=m.answer;p.max_tokens=m.reasoning+m.answer;p.context=m.context;}
// Thermal total limit and context capacity remain independent hard ceilings.
inline int generation_capacity(const Profile& p,int prompt_tokens){return std::max(0,std::min(p.max_tokens,p.context-prompt_tokens));}
// Reserve an answer share even when thermal/context limits reduce generation.
inline int effective_reasoning_limit(const Profile& p,int capacity){
    if(p.reasoning_tokens<0)return capacity;
    if(capacity<=1)return 0;
    const auto intended=std::max(1,p.reasoning_tokens+std::max(0,p.answer_tokens));
    return std::min({p.reasoning_tokens,capacity-1,static_cast<int>(static_cast<long long>(capacity)*p.reasoning_tokens/intended)});
}
inline bool valid_context(int n){return n>=2048&&n<=32768;}
inline bool valid_budget(int n){return n>=1&&n<=12288;}
}
