#pragma once

#include "catai/ConversationMemory.hpp"
#include "catai/PatchSession.hpp"
#include "catai/RepairSession.hpp"
#include "catai/Repository.hpp"
#include "catai/ResourceController.hpp"

#include <iosfwd>
#include <string>
#include <vector>

namespace catai {

struct SessionStatistics {
    long long requests = 0, completed = 0, limited = 0, cancelled = 0, failed = 0;
    long long tokens = 0, reasoning = 0, answer = 0, injected = 0, elapsed_ns = 0;
    long long cooling_ns = 0, cooling_cycles = 0, stagnation = 0, progress = 0;
};

/**
 * State for one persistent CatAI session. A single owner serialises commands
 * and requests. No permission broker, native GUI or signal handler is owned
 * here; those remain with the operator interface.
 */
struct SessionState {
    Profile profile = default_profile();
    int rate = 10;
    bool direct = false;
    bool interactive = false;
    std::string comfort_mode = "balanced", reasoning_mode = "backend-managed";

    ConversationMemory memory;
    Repository repo;
    PatchSession patch;
    RepairSession repair;

    bool patch_inference = false, fifo_inference = false;
    std::string fifo_prompt, fifo_evidence, fifo_answer, fifo_status = "none";
    int fifo_attempts = 0;
    std::string verification_status = "none", verification_path, diagnostics;

    bool adaptive_reasoning = false, adaptive_context = false, strategy_enabled = false;
    std::string last_assessment = "none", last_allocation = "none";

    ResourceController controller;
    ResourceController::Clock::time_point next_allowed{};
    SessionStatistics statistics;
    std::vector<std::string> thermal_history;

    void reset_fifo();
    void write_report(std::ostream& out) const;
};

void write_process_usage(std::ostream& out);

} // namespace catai
