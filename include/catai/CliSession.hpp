#pragma once
#include "catai/InferenceSession.hpp"
#include <csignal>
#include <string>

namespace catai::cli {

// The terminal adapter is the only owner of terminal commands, approval
// prompts, colour and SIGINT state. GUI code uses run_inference directly.
void print_budgets(const SessionState& session);
void print_thermal(ThermalState state, bool color);

int run_session(SessionState& session, InferenceBackend& client,
                ThermalMonitor& monitor, const std::string& gguf,
                std::string prompt, bool color, bool show_thinking,
                volatile std::sig_atomic_t& interrupted);

} // namespace catai::cli
