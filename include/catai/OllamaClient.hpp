#pragma once
#include "catai/InferenceBackend.hpp"
#include <stdexcept>
namespace catai {
class Cancelled : public std::runtime_error { public: Cancelled():std::runtime_error("Inference cancelled"){} };
class OllamaClient final : public InferenceBackend {
public:
    OllamaClient();
    std::vector<std::string> models() override;
    InferenceResult generate(const Profile&, const std::string&, Cancel = {}) override;
    void unload(const Profile&) override;
    static std::string request_body(const Profile&, const std::string&);
    static InferenceResult parse_result(const std::string&);
    static std::vector<std::string> parse_models(const std::string&);
private:
    std::string request(const char* path, const std::string* body, Cancel cancel = {}, long timeout_ms = 600000);
};
}
