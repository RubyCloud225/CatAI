#include "catai/InferenceSession.hpp"
#include "catai/OllamaClient.hpp"

#include <atomic>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace catai;

class FakeBackend final : public InferenceBackend {
public:
    InferenceResult result;
    bool streaming = false, fail = false;
    int ordinary = 0, structured = 0, unloads = 0;
    std::string input;
    Profile effective = default_profile();
    std::function<void()> before_cancel;
    FakeBackend() {
        result.text = "answer";
        result.thinking = "reasoning";
        result.reason = "stop";
        result.tokens = 7;
        result.reasoning_count = 3;
        result.answer_count = 4;
        result.total_ns = 2000000;
        result.cooling_ns = 1000000;
        result.cooling_cycles = 1;
    }
    bool supports_streaming() const override { return streaming; }
    std::vector<std::string> models() override { return {"fixture"}; }
    void unload(const Profile&) override { ++unloads; }
    bool callback_present() const { return static_cast<bool>(stream_); }
    InferenceResult generate(const Profile& p, const std::string& text, Cancel cancel) override {
        ++ordinary;
        return run(p, text, cancel);
    }
    InferenceResult generate_patch(const Profile& p, const std::string& text, Cancel cancel) override {
        ++structured;
        return run(p, text, cancel);
    }
private:
    InferenceResult run(const Profile& p, const std::string& text, const Cancel& cancel) {
        effective = p;
        input = text;
        if (before_cancel) before_cancel();
        if (cancel && cancel()) throw Cancelled();
        if (fail) throw std::runtime_error("fixture failure");
        if (streaming && stream_) {
            stream_(true, result.thinking);
            stream_(false, result.text);
        }
        return result;
    }
};

struct Capture {
    std::string diagnostics, thinking, answer;
    std::vector<SessionPhase> phases;
    int ended = -1, finished = 0;
    void receive(const SessionEvent& e) {
        switch (e.kind) {
            case SessionEventKind::Diagnostic: diagnostics += std::string(e.text) + "\n"; break;
            case SessionEventKind::ModelChunk: (e.thinking ? thinking : answer) += e.text; break;
            case SessionEventKind::ModelFinished: ++finished; break;
            case SessionEventKind::Phase:
                phases.push_back(e.phase);
                if (e.phase == SessionPhase::Idle) ended = e.status;
                break;
        }
    }
};

int main() {
    int failures = 0;
    const auto check = [&](bool ok, const char* what) {
        if (!ok) { std::cerr << "FAIL: " << what << '\n'; ++failures; }
    };
    std::atomic<ThermalState> thermal{ThermalState::Nominal};
    ThermalMonitor monitor([&] { return thermal.load(); });
    SessionState s;
    s.interactive = true;
    s.profile.context = 8192;
    s.profile.max_tokens = 1024;
    s.profile.cooldown_seconds = 0;
    FakeBackend backend;
    Capture capture;
    bool cancel = false;
    RequestHooks hooks;
    hooks.cancelled = [&] { return cancel; };
    hooks.on_event = [&](const SessionEvent& event) { capture.receive(event); };

    check(run_inference(s, backend, monitor, "hello", hooks) == 0, "buffered request");
    check(capture.answer == "answer" && capture.thinking == "reasoning" && capture.finished == 1,
          "reasoning and answer delivered separately");
    check(capture.phases == std::vector<SessionPhase>{SessionPhase::Admitting, SessionPhase::Generating,
                                                     SessionPhase::Idle} && capture.ended == 0, "phase events");
    check(s.statistics.requests == 1 && s.statistics.completed == 1 && s.statistics.tokens == 7 &&
          s.statistics.cooling_cycles == 1 && s.thermal_history.size() == 1, "metrics retained");
    check(s.memory.turns().size() == 1 && !backend.callback_present(), "memory and callback lifetime");

    capture = {};
    backend.streaming = true;
    check(run_inference(s, backend, monitor, "another question", hooks) == 0, "streamed request");
    check(capture.answer == "answer" && capture.thinking == "reasoning" && capture.finished == 1,
          "no duplicate final streaming text");
    check(backend.input.find("Previous user: hello") != std::string::npos, "session memory reused");

    backend.result.reason = "length";
    const auto saved = s.memory.turns().size();
    check(run_inference(s, backend, monitor, "limited", hooks) == 0 &&
          s.statistics.limited == 1 && s.memory.turns().size() == saved, "limited output not remembered");
    backend.result.reason = "stop";
    s.patch_inference = true;
    s.repair.task = "fix fixture";
    check(run_inference(s, backend, monitor, "patch prompt", hooks) == 0 &&
          backend.structured == 1 && s.patch.model == "answer" &&
          s.memory.turns().size() == saved, "structured proposal stays separate");
    s.patch_inference = false;
    s.fifo_inference = true;
    check(run_inference(s, backend, monitor, "FIFO prompt", hooks) == 0 &&
          backend.structured == 2 && s.fifo_answer == "answer", "FIFO capture");
    s.fifo_inference = false;
    s.reset_fifo();
    check(s.fifo_answer.empty() && s.fifo_status == "none" && s.fifo_attempts == 0, "FIFO reset");

    s.direct = true;
    s.strategy_enabled = true;
    hooks.retrieve_strategy = [](const std::string&) { return "fixture advice"; };
    check(run_inference(s, backend, monitor, "write function", hooks) == 0 &&
          backend.input.find("fixture advice") != std::string::npos, "bounded reviewed strategy");
    hooks.retrieve_strategy = [](const std::string&) -> std::string { throw std::runtime_error("unavailable"); };
    check(run_inference(s, backend, monitor, "write function", hooks) == 0 &&
          !s.strategy_enabled, "strategy bridge failure disables retrieval");

    backend.fail = true;
    const auto before_error = s.statistics.tokens;
    capture = {};
    check(run_inference(s, backend, monitor, "error", hooks) == 1 &&
          s.statistics.failed == 1 && s.statistics.tokens == before_error &&
          capture.ended == 1 && !backend.callback_present(), "failed request cleans up");
    backend.fail = false;

    cancel = true;
    capture = {};
    check(run_inference(s, backend, monitor, "cancel", hooks) == 130 &&
          s.statistics.cancelled == 1 && capture.ended == 130 &&
          s.statistics.tokens == before_error && !backend.callback_present(), "cancelled request cleans up");
    cancel = false;

    // Cancellation during the cooling phase must not discard the cooldown deadline.
    s.profile.cooldown_seconds = 1;
    hooks.on_event = [&](const SessionEvent& event) {
        capture.receive(event);
        if (event.kind == SessionEventKind::Phase && event.phase == SessionPhase::Cooling) cancel = true;
    };
    capture = {};
    check(run_inference(s, backend, monitor, "cooldown", hooks) == 0 &&
          s.next_allowed > ResourceController::Clock::now() &&
          capture.phases.size() == 4 && capture.phases[2] == SessionPhase::Cooling,
          "cooldown phase and persisted deadline");
    check(run_inference(s, backend, monitor, "blocked by cooldown", hooks) == 130 &&
          s.statistics.cancelled == 2, "cooldown admission cancellation");
    cancel = false;

    // Use a fresh session so the preserved cooldown isn't bypassed in production.
    SessionState thermal_session;
    thermal.store(ThermalState::Unknown);
    hooks.on_event = [&](const SessionEvent& event) { capture.receive(event); };
    check(run_inference(thermal_session, backend, monitor, "unknown thermal", hooks) == 0 &&
          backend.effective.max_tokens <= 512 && thermal_session.memory.turns().empty(),
          "unknown telemetry retains restricted budget and noninteractive memory rule");

    thermal.store(ThermalState::Nominal);
    // Change the provider during a request and request operator cancellation
    // after thermal detection so the test doesn't wait through recovery.
    backend.before_cancel = [&] { thermal.store(ThermalState::Serious); };
    hooks.on_event = [&](const SessionEvent& event) {
        capture.receive(event);
        if (event.kind == SessionEventKind::Phase && event.phase == SessionPhase::Cooling) cancel = true;
    };
    capture = {};
    check(run_inference(thermal_session, backend, monitor, "thermal cancellation", hooks) == 75 &&
          backend.unloads == 1 && thermal_session.statistics.cancelled == 1 &&
          capture.ended == 75 && !backend.callback_present() && thermal_session.controller.cancel(),
          "thermal cancellation and unload");
    backend.before_cancel = {};

    std::ostringstream report;
    s.write_report(report);
    check(report.str().find("Session | requests: ") != std::string::npos &&
          report.str().find("Current comfort: ") != std::string::npos, "report from state");

    if (!failures) std::cout << "Inference session: all checks passed\n";
    return failures ? 1 : 0;
}
