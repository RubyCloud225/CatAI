#pragma once

#include "catai/Comfort.hpp"
#include "catai/NativeModelFormat.hpp"
#include "catai/ReasoningBudget.hpp"
#include <algorithm>
#include <optional>

namespace catai {

// Desktop policy separates total answer capacity from thermal intensity.
// ResourceController still applies its independent emergency/unknown ceilings.
inline Profile desktop_inference_profile(Profile p,const Comfort& comfort,int answer_budget,
                                        std::optional<NativeModelFormat> format,
                                        const ReasoningMode& reasoning) {
    const int answer=std::clamp(answer_budget,2048,8192);
    apply_comfort(p,comfort);
    p.cooldown_seconds=comfort.rest;
    p.require_nominal_start=comfort.name=="cool";
    p.batch=comfort.name=="cool"?8:comfort.name=="balanced"?16:32;
    p.threads=comfort.name=="cool"?1:2;
    p.reasoning_tokens=-1; p.answer_tokens=-1; p.max_tokens=answer;
    if(format==NativeModelFormat::DeepSeekR1) {
        p.reasoning_tokens=reasoning.reasoning; p.answer_tokens=answer;
        p.max_tokens=answer+reasoning.reasoning;
    } else if(format==NativeModelFormat::Qwen25Coder) {
        p.reasoning_tokens=0; p.answer_tokens=answer;
    }
    // Reserve room for the prompt/history without preallocating research-sized
    // contexts for ordinary coding. The thermal controller may reduce this.
    p.context=std::max(4096,p.max_tokens+2048);
    return p;
}

} // namespace catai
