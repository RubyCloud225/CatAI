#include "catai/Profile.hpp"
#include <iostream>
#include <string_view>
int main(int argc, char** argv) {
    const auto* profile = &catai::default_profile();
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << "Usage: catai [--profile eco|balanced|reasoning|advanced]\n";
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--profile") {
        profile = catai::find_profile(argv[2]);
        if (!profile) { std::cerr << "Unknown profile\n"; return 2; }
    } else if (argc != 1) { std::cerr << "Invalid arguments; use --help\n"; return 2; }
    std::cout << "CatAI 0.1.0 | P0-001\nProfile: " << profile->name
              << "\nModel: " << profile->model << "\nContext: " << profile->context
              << "\nMax tokens: " << profile->max_tokens << "\nThreads: " << profile->threads
              << "\nBatch: " << profile->batch << "\nInference: not implemented (P0-002)\n";
}
