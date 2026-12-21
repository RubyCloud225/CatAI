#pragma once
#include "catai/InferenceBackend.hpp"
#include "catai/NativeModelFormat.hpp"
#include <memory>
namespace catai {
class LlamaBackend final: public InferenceBackend {
public:
    LlamaBackend(std::string path,int rate,NativeModelFormat format=NativeModelFormat::DeepSeekR1);
    ~LlamaBackend() override;
    bool supports_streaming() const override {return true;}
    bool set_rate(int rate) override {if(rate<1||rate>60)return false;rate_=rate;return true;}
    std::vector<std::string> models() override {return {path_};}
    InferenceResult generate(const Profile&,const std::string&,Cancel={}) override;
    InferenceResult generate_patch(const Profile&,const std::string&,Cancel={}) override;
    void unload(const Profile&) override;
private:
    enum class GenerationMode {Conversational, StructuredPatch};
    InferenceResult generate_impl(const Profile&,const std::string&,Cancel,GenerationMode);
    struct State; std::unique_ptr<State> state_; std::string path_; int rate_; NativeModelFormat format_;
};
}
