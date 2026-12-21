#include "catai/DesktopInferencePolicy.hpp"
#include <cassert>
#include <iostream>
using namespace catai;
int main(){
    const auto initial=profiles[4];
    const auto cool=*find_comfort("cool");
    const auto reasoning=*find_reasoning("balanced");
    auto q=native_model_format("qwen2.5-coder:7b");
    auto d=native_model_format("deepseek-r1:1.5b");
    assert(q==NativeModelFormat::Qwen25Coder && d==NativeModelFormat::DeepSeekR1);
    assert(!native_model_format("qwen2.5-coder:7b-base") && !native_model_format("unknown:latest"));
    for(auto c:comfort_modes) {
        auto p=desktop_inference_profile(initial,c,4096,std::nullopt,reasoning);
        assert(p.context==6144 && p.max_tokens==4096 && p.cooldown_seconds==c.rest);
        assert(p.require_nominal_start==(c.name=="cool"));
        assert(p.batch==(c.name=="cool"?8:c.name=="balanced"?16:32));
    }
    auto native=desktop_inference_profile(initial,cool,4096,q,reasoning);
    assert(native.reasoning_tokens==0 && native.answer_tokens==4096 && native.batch==8 && native.threads==1);
    auto deep=desktop_inference_profile(initial,cool,4096,d,reasoning);
    assert(deep.reasoning_tokens==1024 && deep.answer_tokens==4096 && deep.max_tokens==5120);
    assert(native_prompt(*q,"tokenizer",true).ends_with("<|im_start|>assistant\n"));
    assert(native_prompt(*q,"tokenizer",true).find("<think>")==std::string::npos);
    assert(native_prompt(*d,"tokenizer",false).ends_with("<think>\n"));
    std::cout<<"PASS desktop comfort, answer budgets, native model templates\n";
}
