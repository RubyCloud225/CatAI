#include "catai/CliOptions.hpp"

#include <initializer_list>
#include <iostream>
#include <vector>

using catai::cli::Options;

static Options parse(std::initializer_list<const char*> flags, bool color = true) {
    std::vector<const char*> argv{"catai"};
    argv.insert(argv.end(), flags.begin(), flags.end());
    return catai::cli::parse_options(static_cast<int>(argv.size()), argv.data(), color);
}

int main() {
    int failures = 0;
    const auto check = [&](bool ok, const char* name) {
        if (!ok) {
            ++failures;
            std::cerr << "FAIL: " << name << '\n';
        }
    };
    auto defaults = parse({});
    check(defaults.error.empty() && defaults.profile->name == "advanced-eco" &&
          defaults.rate == 10 && defaults.action.empty() && defaults.prompt.empty() &&
          defaults.gguf.empty() && defaults.gpu_override == -1 && defaults.color &&
          !defaults.rate_set && defaults.show_thinking && !defaults.help, "defaults");
    check(!parse({}, false).color, "noninteractive color default");
    check(!parse({"--no-color"}).color, "color override");
    check(parse({"--hide-thinking", "--show-thinking"}).show_thinking, "thinking last wins");
    check(!parse({"--show-thinking", "--hide-thinking"}).show_thinking, "hide thinking");
    check(parse({"--help", "--invalid"}).help, "help short-circuits");
    check(parse({"--invalid", "--help"}).error == "Invalid arguments; use --help", "earlier error wins");

    for (auto action : {"--models", "--status", "--thermal", "--unload", "--interactive"}) {
        auto opts = parse({action});
        check(opts.error.empty() && opts.action == action, "action selection");
    }
    auto prompt = parse({"--prompt", "line one\nline two", "--profile", "eco"});
    check(prompt.error.empty() && prompt.profile->name == "eco" &&
          prompt.action == "--prompt" && prompt.prompt == "line one\nline two", "literal multiline prompt");
    check(parse({"--prompt", "--help"}).prompt == "--help", "flag-like prompt is literal");
    check(parse({"--prompt"}).error == "Missing prompt", "missing prompt");
    check(parse({"--interactive", "--thermal"}).error == "Invalid arguments; use --help", "duplicate actions");

    for (const auto& profile : catai::profiles) {
        auto options = parse({"--profile", profile.name.data()});
        check(options.error.empty() && options.profile == &profile, "profile lookup");
    }
    check(parse({"--profile", "missing"}).error == "Unknown profile", "unknown profile");
    check(parse({"--profile", "eco", "--profile", "balanced"}).profile->name == "balanced", "profile last wins");
    check(parse({"--profile"}).error == "Invalid arguments; use --help", "missing profile");
    check(parse({"--gguf"}).error == "Invalid arguments; use --help", "missing GGUF");
    check(parse({"--rate"}).error == "Invalid arguments; use --help", "missing rate");
    check(parse({"--gpu-layers"}).error == "Invalid arguments; use --help", "missing layers");

    for (auto invalid : {"0", "61", "-1", "3x", "1.0", "+10", "", "999999999999999999999"}) {
        check(parse({"--gguf", "model.gguf", "--rate", invalid}).error == "Invalid rate", "invalid rate");
    }
    for (auto valid : {"1", "60", "10"}) {
        auto opts = parse({"--gguf", "/model path/model.gguf", "--rate", valid, "--interactive"});
        check(opts.error.empty() && opts.rate_set && opts.gguf == "/model path/model.gguf", "valid direct configuration");
    }
    check(parse({"--rate", "10"}).error == "--rate requires --gguf", "rate requires model");
    check(parse({"--rate", "10", "--gguf", ""}).error == "--rate requires --gguf", "empty GGUF");
    check(parse({"--gguf", "x", "--rate", "10", "--rate", "20"}).rate == 20, "rate last wins");

    for (auto invalid : {"0", "49", "-1", "16x", "", "+16", "999999999999999999999"}) {
        check(parse({"--profile", "advanced-hybrid", "--gpu-layers", invalid}).error ==
              "Invalid GPU layer count (1..48)", "invalid layers");
    }
    auto hybrid = parse({"--gpu-layers", "48", "--profile", "advanced-hybrid"});
    check(hybrid.error.empty() && hybrid.gpu_override == 48 &&
          hybrid.profile->name == "advanced-hybrid", "hybrid override");
    check(parse({"--gpu-layers", "1", "--profile", "advanced-hybrid"}).gpu_override == 1, "minimum layers");
    check(parse({"--gpu-layers", "8", "--profile", "eco"}).error ==
          "--gpu-layers requires advanced-hybrid", "profile enforcement");
    check(parse({"--gpu-layers", "8", "--rate", "10"}).error ==
          "--rate requires --gguf", "validation order");

    if (!failures) std::cout << "CLI options: all checks passed\n";
    return failures ? 1 : 0;
}
