#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace catai {

enum class NativeModelFormat { DeepSeekR1, Qwen25Coder };

// Only offer a native route for the known instruction-model tags. Arbitrary
// Ollama models retain their own templates and backend-managed inference.
inline std::optional<NativeModelFormat> native_model_format(std::string_view tag) {
    if(tag=="deepseek-r1:1.5b" || tag=="deepseek-r1:14b")
        return NativeModelFormat::DeepSeekR1;
    constexpr std::array<std::string_view,7> sizes{"0.5b","1.5b","3b","7b","14b","32b","latest"};
    constexpr std::string_view prefix="qwen2.5-coder:";
    if(tag.starts_with(prefix)) for(auto size:sizes)
        if(tag.substr(prefix.size())==size) return NativeModelFormat::Qwen25Coder;
    return std::nullopt;
}

inline std::string native_prompt(NativeModelFormat format,std::string_view prompt,bool direct) {
    if(format==NativeModelFormat::Qwen25Coder)
        return "<|im_start|>system\nYou are a helpful coding assistant.<|im_end|>\n"
               "<|im_start|>user\n"+std::string(prompt)+"<|im_end|>\n<|im_start|>assistant\n";
    return "<｜User｜>"+std::string(prompt)+"<｜Assistant｜><think>\n"+(direct?"</think>\n":"");
}

} // namespace catai
