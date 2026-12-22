#pragma once
#include "catai/InferenceBackend.hpp"
#include <QString>

namespace catai::desktop {
// Explicitly configured, trusted local executable and private model directory.
class MahqBackend final : public InferenceBackend {
public:
    static bool configured();
    MahqBackend();
    std::vector<std::string> models() override;
    InferenceResult generate(const Profile&, const std::string&, Cancel = {}) override;
    void unload(const Profile&) override; // process already exited after each request
private:
    QString executable_, model_;
};
}
