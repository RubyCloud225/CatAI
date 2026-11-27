#include "catai/Profile.hpp"
namespace catai {
const Profile* find_profile(std::string_view name) noexcept {
    for (const auto& p : profiles) if (p.name == name) return &p;
    return nullptr;
}
const Profile& default_profile() noexcept { return profiles[1]; }
}
