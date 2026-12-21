#pragma once

#include "catai/InferenceBackend.hpp"
#include "catai/SessionState.hpp"
#include "catai/TaskClassifier.hpp"
#include "catai/TerminalStyle.hpp"
#include "catai/ThermalMonitor.hpp"

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace catai {

enum class SessionEventKind { Diagnostic, ModelChunk, ModelFinished, Phase };
enum class SessionPhase { Admitting, Generating, Cooling, Idle };

/**
 * Synchronous output event. Text is borrowed for this callback only.
 * Asynchronous front ends must copy it before queueing an event.
 * The model chunk is data, never a command or an approval.
 */
struct SessionEvent {
    SessionEventKind kind = SessionEventKind::Diagnostic;
    std::string_view text;
    std::optional<Tone> tone;
    bool error_output = false;
    bool flush = false;
    bool leading_newline = false;
    bool thinking = false;
    SessionPhase phase = SessionPhase::Idle;
    int status = 0;
};

struct RequestHooks {
    // The owner resets its cancellation source before each request.
    Cancel cancelled;
    // Non-throwing synchronous consumer; do not re-enter the session.
    std::function<void(const SessionEvent&)> on_event;
    // Operator-configured reviewed guidance only. No other tool dispatch.
    std::function<std::string(const std::string&)> retrieve_strategy;
};

std::string describe_task(const TaskAssessment& assessment);

/**
 * Run one synchronous request; the caller serialises requests, commands,
 * unload and configuration changes. A GUI may run this on its own worker.
 * Preserves the existing resource policy, return codes and memory rules.
 */
int run_inference(SessionState& session, InferenceBackend& backend,
                  ThermalMonitor& monitor, const std::string& prompt,
                  const RequestHooks& hooks = {});

} // namespace catai
