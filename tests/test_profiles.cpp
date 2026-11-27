#include "catai/Profile.hpp"
#include <iostream>
#include <set>
int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* msg) { if (!ok) { ++failures; std::cerr << msg << '\n'; } };
    check(catai::default_profile().name == "advanced-eco", "Default must be advanced-eco");
    check(catai::find_profile("invalid") == nullptr, "Unknown profile must fail");
    check(catai::find_profile("") == nullptr, "Empty profile must fail");
    std::set<std::string_view> names;
    for (const auto& p : catai::profiles) {
        check(names.insert(p.name).second, "Duplicate name");
        check(catai::find_profile(p.name) == &p, "Lookup mismatch");
        check(!p.model.empty(), "Missing model");
        check(p.context > 0 && p.max_tokens > 0 && p.max_tokens <= p.context, "Invalid token limits");
        check(p.threads > 0 && p.batch > 0 && p.batch <= p.context, "Invalid compute limits");
        check(p.temperature >= 0 && p.temperature <= 2, "Invalid temperature");
    }
    return failures ? 1 : 0;
}
