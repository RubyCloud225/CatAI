#pragma once
#include "catai/Profile.hpp"
#include <functional>
#include <string>
#include <vector>
namespace catai {
using Cancel = std::function<bool()>;
struct InferenceResult {
    std::string text, thinking, reason;
    long long tokens{}, evaluation_ns{}, total_ns{}, load_ns{};
    double tokens_per_second() const noexcept {
        return evaluation_ns > 0 ? static_cast<double>(tokens)*1e9 / static_cast<double>(evaluation_ns) : 0.;
    }
};
class InferenceBackend {
public:
    virtual ~InferenceBackend() = default;
    virtual std::vector<std::string> models() = 0;
    virtual InferenceResult generate(const Profile&, const std::string&, Cancel = {}) = 0;
    virtual void unload(const Profile&) = 0;
};
}
