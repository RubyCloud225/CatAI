#pragma once
#include <string_view>
#include <cstddef>
namespace catai {
enum class TaskKind { Conversation, SourceExplanation, Coding, Patch, Repair };
enum class TaskComplexity { Simple, Moderate, Complex };
struct TaskAssessment { TaskKind kind; TaskComplexity complexity; int suggested_reasoning; std::string_view reason; };
inline constexpr std::string_view task_name(TaskKind k) {
    switch(k){case TaskKind::Conversation:return "conversation";case TaskKind::SourceExplanation:return "source-explanation";case TaskKind::Coding:return "coding";case TaskKind::Patch:return "patch";case TaskKind::Repair:return "repair";}return "unknown";
}
inline constexpr std::string_view complexity_name(TaskComplexity c){switch(c){case TaskComplexity::Simple:return "simple";case TaskComplexity::Moderate:return "moderate";case TaskComplexity::Complex:return "complex";}return "unknown";}
inline constexpr bool ascii_word(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';}
inline constexpr char lower_ascii(char c){return c>='A'&&c<='Z'?static_cast<char>(c-'A'+'a'):c;}
inline bool has_word(std::string_view s,std::string_view w){
    if(w.empty()||w.size()>s.size())return false;
    for(std::size_t i=0;i<=s.size()-w.size();++i){if(i&&ascii_word(s[i-1]))continue;if(i+w.size()<s.size()&&ascii_word(s[i+w.size()]))continue;std::size_t j=0;while(j<w.size()&&lower_ascii(s[i+j])==w[j])++j;if(j==w.size())return true;}return false;
}
// Advisory only. Trusted dispatch flags take precedence over prompt text.
inline TaskAssessment classify_task(std::string_view task,bool source=false,bool patch=false,bool repair=false){
    using K=TaskKind;using C=TaskComplexity;
    if(repair)return {K::Repair,C::Complex,1024,"compiler-feedback correction"};
    if(patch)return {K::Patch,C::Moderate,1024,"structured source amendment"};
    if(task.size()>2048)return {K::Conversation,C::Complex,1024,"long request; conservative fallback"};
    auto word=[&](std::string_view w){return has_word(task,w);};
    const bool complex=word("concurrent")||word("concurrency")||word("thread-safe")||word("deadlock")||word("architecture")||word("security")||word("debug")||word("refactor")||word("race")||word("benchmark")||word("prove")||word("distributed");
    const bool code=word("code")||word("implement")||word("function")||word("class")||word("algorithm")||word("compile")||word("test")||word("write")||complex;
    if(complex)return {K::Coding,C::Complex,1024,"complexity keyword; conservative budget"};
    if(source)return {K::SourceExplanation,C::Moderate,512,"selected repository context"};
    if(code)return {K::Coding,C::Moderate,512,"coding keyword"};
    if(task.size()<=160&&(word("what")||word("define")||word("hello")||word("hi")||word("thanks")))return {K::Conversation,C::Simple,256,"short informational or greeting request"};
    return {K::Conversation,C::Moderate,1024,"uncertain task; conservative fallback"};
}
}
