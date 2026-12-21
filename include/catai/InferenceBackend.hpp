#pragma once
#include "catai/Profile.hpp"
#include "catai/StreamRenderer.hpp"
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>
namespace catai {
using Cancel = std::function<bool()>;
struct InferenceResult {
    std::string text, thinking, reason;
    long long tokens{}, evaluation_ns{}, total_ns{}, load_ns{};
    long long reasoning_count{}, answer_count{}, injected_count{};
    bool forced_transition{}, stagnation_transition{};
    long long cooling_ns{};
    int cooling_cycles{}, final_rate{};
    int progress_windows{}, progress_alerts{}, progress_similarity{};
    double tokens_per_second() const noexcept {
        return evaluation_ns > 0 ? static_cast<double>(tokens)*1e9 / static_cast<double>(evaluation_ns) : 0.;
    }
};
class InferenceBackend {
public:
    virtual ~InferenceBackend() = default;
    virtual bool supports_streaming() const {return false;}
    virtual void set_stream(Stream stream) {stream_=std::move(stream);}
    virtual void set_cooling(std::function<void(bool)> cooling) {cooling_=std::move(cooling);}
    virtual bool set_rate(int) {return false;}
    virtual std::vector<std::string> models() = 0;
    virtual InferenceResult generate(const Profile&, const std::string&, Cancel = {}) = 0;
    virtual InferenceResult generate_patch(const Profile&, const std::string&, Cancel = {}) {throw std::runtime_error("Structured amendments require the direct GGUF backend");}
    virtual void unload(const Profile&) = 0;
protected: Stream stream_; std::function<void(bool)> cooling_;
};
}
