#pragma once

#include "catai/Profile.hpp"
#include <charconv>
#include <string>
#include <string_view>
#include <system_error>

namespace catai::cli {

inline constexpr std::string_view usage =
    "Usage: catai [--profile eco|balanced|reasoning|advanced|advanced-eco|advanced-cool|advanced-hybrid] "
    "[--gpu-layers 1..48 (hybrid only)] [--gguf PATH --rate 1..60] [--no-color] "
    "[--show-thinking|--hide-thinking] [--models|--status|--thermal|--unload|--interactive|--prompt TEXT]\n";

/** Command-line input only; no backend, terminal or filesystem access. */
struct Options {
    const Profile* profile = &default_profile();
    bool color = false;
    std::string action;
    std::string prompt;
    int gpu_override = -1;
    int rate = 10;
    std::string gguf;
    bool rate_set = false;
    bool show_thinking = true;
    bool help = false;
    std::string_view error;
};

inline bool read_integer(std::string_view value, int& result, int low, int high) {
    const auto [end, ec] =
        std::from_chars(value.data(), value.data() + value.size(), result);
    return ec == std::errc{} && end == value.data() + value.size() &&
           result >= low && result <= high;
}

inline bool is_action(std::string_view argument) {
    return argument == "--models" || argument == "--status" ||
           argument == "--unload" || argument == "--thermal" ||
           argument == "--interactive" || argument == "--prompt";
}

/** Preserve existing flag order, defaults, error messages and action rules. */
inline Options parse_options(int argc, const char* const* argv, bool default_color) {
    Options options;
    options.color = default_color;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];

        if (arg == "--help") {
            options.help = true;
            return options;
        }
        if (arg == "--gguf" && i + 1 < argc) {
            options.gguf = argv[++i];
            continue;
        }
        if (arg == "--rate" && i + 1 < argc) {
            options.rate_set = true;
            if (!read_integer(argv[++i], options.rate, 1, 60)) {
                options.error = "Invalid rate";
                return options;
            }
            continue;
        }
        if (arg == "--gpu-layers" && i + 1 < argc) {
            if (!read_integer(argv[++i], options.gpu_override, 1, 48)) {
                options.error = "Invalid GPU layer count (1..48)";
                return options;
            }
            continue;
        }
        if (arg == "--show-thinking" || arg == "--hide-thinking") {
            options.show_thinking = arg == "--show-thinking";
            continue;
        }
        if (arg == "--no-color") {
            options.color = false;
            continue;
        }
        if (arg == "--profile" && i + 1 < argc) {
            options.profile = find_profile(argv[++i]);
            if (!options.profile) {
                options.error = "Unknown profile";
                return options;
            }
            continue;
        }
        if (options.action.empty() && is_action(arg)) {
            options.action = arg;
            if (arg == "--prompt") {
                if (i + 1 >= argc) {
                    options.error = "Missing prompt";
                    return options;
                }
                options.prompt = argv[++i];
            }
            continue;
        }
        options.error = "Invalid arguments; use --help";
        return options;
    }

    if (options.rate_set && options.gguf.empty()) {
        options.error = "--rate requires --gguf";
    } else if (options.gpu_override >= 0 &&
               options.profile->name != "advanced-hybrid") {
        options.error = "--gpu-layers requires advanced-hybrid";
    }
    return options;
}

} // namespace catai::cli
