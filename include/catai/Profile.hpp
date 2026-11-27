#pragma once
#include <array>
#include <string_view>
namespace catai {
struct Profile {
    std::string_view name, model;
    int context, max_tokens, threads, batch;
    double temperature;
};
inline constexpr std::array<Profile, 5> profiles{{
    {"eco", "cat-ai-eco-coding", 2048, 1024, 2, 64, 0.3},
    {"balanced", "cat-ai-eco-coding-7b", 2048, 1024, 2, 64, 0.3},
    {"reasoning", "cat-ai-eco-reasoning", 2048, 1024, 2, 64, 0.6},
    {"advanced", "cat-ai-coding", 4096, 2048, 2, 64, 0.3},
    {"advanced-eco", "cat-ai-advanced-eco", 2048, 1024, 2, 32, 0.6}
}};
const Profile* find_profile(std::string_view name) noexcept;
const Profile& default_profile() noexcept;
}
