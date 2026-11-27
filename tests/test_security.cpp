#include "catai/Security.hpp"
#include <string_view>
int main() {
    using namespace catai;
    SecurityBoundary b;
    for (auto c : {Capability::ReadWorkspace, Capability::WriteWorkspace, Capability::Compile, Capability::Execute, Capability::Network, Capability::HostShell})
        if (b.allows(c)) return 1;
    return b.status().find("LOCKED") == std::string_view::npos;
}
