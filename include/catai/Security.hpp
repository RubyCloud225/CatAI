#pragma once
#include <string_view>
namespace catai {
// No model tool execution is implemented. A CLI installation or a successful
// probe alone must never grant capabilities to an inference session.
enum class Capability { ReadWorkspace, WriteWorkspace, Compile, Execute, Network, HostShell };
struct SecurityBoundary {
    constexpr bool allows(Capability) const noexcept { return false; }
    constexpr std::string_view status() const noexcept {
        return "LOCKED | native process is NOT sandboxed | model tools: denied | OpenShell acceptance pending";
    }
};
}
