#pragma once
#include "catai/Profile.hpp"
#include "catai/TaskClassifier.hpp"
#include <algorithm>
namespace catai {
// Reduce only clear low-risk requests. Preserve all coding and repair budgets
// until quality benchmarks justify reducing them. Never expand thermal limits.
inline Profile allocate_reasoning(Profile p, const TaskAssessment& a, bool enabled) {
    if (!enabled || p.reasoning_tokens <= 0 || p.answer_tokens <= 0 || p.max_tokens <= 0) return p;
    int r=0, answer=0;
    if (a.kind==TaskKind::Conversation && a.complexity==TaskComplexity::Simple) {r=256; answer=1024;}
    else if (a.kind==TaskKind::SourceExplanation && a.complexity==TaskComplexity::Moderate) {r=512; answer=2048;}
    else return p;
    p.reasoning_tokens=std::min(p.reasoning_tokens,r);
    p.answer_tokens=std::min(p.answer_tokens,answer);
    p.max_tokens=std::min(p.max_tokens,p.reasoning_tokens+p.answer_tokens);
    return p;
}
}
