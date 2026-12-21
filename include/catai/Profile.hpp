#pragma once
#include <array>
#include <string_view>
namespace catai {
struct Profile {
    std::string_view name, model;
    int context, max_tokens, threads, batch;
    double temperature;
    bool cpu_only = false;
    int cooldown_seconds = 0;
    int gpu_layers = -1;
    int reasoning_tokens = -1; // -1: backend-managed
    int answer_tokens = -1;
    int interval_seconds = 45, cooling_seconds = 5;
    bool adaptive_pacing = true, detect_stagnation = true;
    bool require_nominal_start = false; // desktop cool-mode admission
};
inline constexpr std::array<Profile, 7> profiles{{
    {"eco", "cat-ai-eco-coding", 2048, 1024, 2, 64, 0.3},
    {"balanced", "cat-ai-eco-coding-7b", 2048, 1024, 2, 64, 0.3},
    {"reasoning", "cat-ai-eco-reasoning", 2048, 1024, 2, 64, 0.6},
    {"advanced", "cat-ai-coding", 4096, 2048, 2, 64, 0.3},
    {"advanced-eco", "cat-ai-advanced-eco", 2048, 1024, 2, 32, 0.6},
    {"advanced-cool", "cat-ai-advanced-eco", 2048, 1024, 2, 16, 0.6, true, 10},
    {"advanced-hybrid", "cat-ai-advanced-eco", 2048, 1024, 2, 16, 0.6, false, 10, 16}
}};
const Profile* find_profile(std::string_view name) noexcept;
const Profile& default_profile() noexcept;
}
