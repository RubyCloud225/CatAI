#include "catai/InferenceSession.hpp"
#include "catai/AdaptiveReasoning.hpp"
#include "catai/OllamaClient.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

namespace catai {

std::string describe_task(const TaskAssessment& a) {
    return std::string(task_name(a.kind)) + " | complexity: " +
           std::string(complexity_name(a.complexity)) + " | suggested reasoning: " +
           std::to_string(a.suggested_reasoning) + " | " + std::string(a.reason) + " | advisory only";
}

namespace {
using S = ThermalState;
using Clock = ResourceController::Clock;
Tone thermal_tone(S s) {
    switch (s) {
        case S::Nominal: return Tone::Green;
        case S::Fair: return Tone::Yellow;
        case S::Serious: return Tone::Orange;
        case S::Critical: return Tone::Red;
        default: return Tone::Grey;
    }
}

struct Publisher {
    const RequestHooks& hooks;
    void event(const SessionEvent& e) const { if (hooks.on_event) hooks.on_event(e); }
    void log(std::string_view text, std::optional<Tone> tone = {}, bool error = false,
             bool flush = false, bool leading = false) const {
        SessionEvent e;
        e.text = text;
        e.tone = tone;
        e.error_output = error;
        e.flush = flush;
        e.leading_newline = leading;
        event(e);
    }
    void phase(SessionPhase phase, int status = 0) const {
        SessionEvent e;
        e.kind = SessionEventKind::Phase;
        e.phase = phase;
        e.status = status;
        event(e);
    }
    void chunk(bool thinking, std::string_view text) const {
        SessionEvent e;
        e.kind = SessionEventKind::ModelChunk;
        e.thinking = thinking;
        e.text = text;
        event(e);
    }
    void finish_model(std::string_view reason) const {
        SessionEvent e;
        e.kind = SessionEventKind::ModelFinished;
        e.text = reason;
        event(e);
    }
};

int run_request(SessionState& s, InferenceBackend& client, ThermalMonitor& monitor,
                const std::string& prompt, const RequestHooks& hooks, const Publisher& out) {
    auto& stats = s.statistics;
    ++stats.requests;
    std::atomic<bool> thermal_cancel{false}, emergency{false}, fair_seen{false};
    const auto interrupted = [&] { return hooks.cancelled && hooks.cancelled(); };
    try {
        out.phase(SessionPhase::Admitting);
        while (Clock::now() < s.next_allowed) {
            if (interrupted()) { ++stats.cancelled; return 130; }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (prompt.empty()) throw std::runtime_error("Empty prompt");

        // Admission/recovery remain single-owner; active cancellation is latched.
        auto state = monitor.sample();
        s.controller.observe(state, Clock::now());
        bool wait_nominal=s.profile.require_nominal_start && state==S::Fair;
        const auto ready=[&] {
            return s.controller.admitted(Clock::now()) && (!wait_nominal || state==S::Nominal);
        };
        if (!ready()) {
            out.phase(SessionPhase::Cooling);
            out.log("[resource] Cooling before inference", Tone::Yellow, false, true);
            if (state == S::Critical) {
                try { client.unload(s.profile); }
                catch (const std::exception& e) { out.log("Unload failed: " + safe_text(e.what()), {}, true); }
            }
            const auto deadline = Clock::now() + std::chrono::minutes(2);
            while (!ready()) {
                if (interrupted()) { ++stats.cancelled; return 130; }
                if (Clock::now() >= deadline) {
                    out.log("Thermal admission timeout; inference refused.", {}, true);
                    ++stats.failed;
                    return 75;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                state = monitor.sample();
                if(s.profile.require_nominal_start && state==S::Fair) wait_nominal=true;
                s.controller.observe(state, Clock::now());
            }
        }

        const auto assessment = classify_task(
            s.fifo_inference ? std::string("behavioral repair") : s.patch_inference ? s.repair.task : prompt,
            !s.repo.context().empty(), s.patch_inference || s.fifo_inference,
            s.fifo_inference || (s.patch_inference && s.repair.in_flight));
        s.last_assessment = describe_task(assessment);
        out.log("[task] " + s.last_assessment, Tone::Grey);
        const auto effective = s.controller.budget(allocate_reasoning(s.profile, assessment,
                                                                       s.adaptive_reasoning && s.direct));
        s.last_allocation = "reasoning: " + std::to_string(effective.reasoning_tokens) +
                            " | answer: " + std::to_string(effective.answer_tokens) +
                            " | total ceiling: " + std::to_string(effective.max_tokens);
        if (s.direct) out.log("[allocation] " + s.last_allocation + " | adaptive: " +
                              (s.adaptive_reasoning ? "on" : "off"));
        out.log("[resource] Effective tokens: " + std::to_string(effective.max_tokens) +
                " | batch: " + std::to_string(effective.batch), Tone::Grey, false, true);
        if (state == S::Unknown) {
            out.log("[resource] Thermal telemetry unavailable; restricted budget", Tone::Yellow, false, true);
        } else if(state==S::Fair) {
            out.log("[resource] Thermal state FAIR; restricted budget", Tone::Yellow, false, true);
        }
        out.phase(SessionPhase::Generating);
        out.log("Generating... Ctrl+C to cancel", Tone::Yellow, false, true);

        // The monitor thread only latches flags. All output is request-owner only.
        const auto check = [&](S value) {
            if (value == S::Fair) fair_seen.store(true);
            if (value == S::Critical) emergency.store(true);
            if (value == S::Serious || value == S::Critical) thermal_cancel.store(true);
        };
        monitor.start(check);
        struct MonitorGuard { ThermalMonitor& monitor; ~MonitorGuard() { monitor.stop(); } } monitor_guard{monitor};
        out.log("[thermal] " + std::string(thermal_name(monitor.sample())),
                thermal_tone(monitor.sample()), false, true);

        client.set_stream([&](bool thinking, std::string_view text) { out.chunk(thinking, text); });
        struct StreamGuard { InferenceBackend& client; ~StreamGuard() { client.set_stream({}); client.set_cooling({}); } } stream_guard{client};
        client.set_cooling([&](bool cooling) {
            out.phase(cooling ? SessionPhase::Cooling : SessionPhase::Generating);
        });

        auto last_state = monitor.sample();
        const auto history_prefix = "Request " + std::to_string(stats.requests) + ": ";
        s.thermal_history.push_back("Request " + std::to_string(stats.requests) +
                                    " initial: " + std::string(thermal_name(last_state)));
        const auto spare = std::max(0, effective.context - effective.max_tokens - 128);
        const auto allowance = std::min<size_t>(4096, static_cast<size_t>(spare) > prompt.size()
                                                     ? static_cast<size_t>(spare) - prompt.size() : 0);
        auto prepared = s.interactive && !s.patch_inference && !s.fifo_inference
                        ? s.memory.prompt(prompt, allowance) : prompt;
        if (s.interactive && !s.patch_inference && !s.fifo_inference && !s.repo.context().empty()) {
            const auto room = static_cast<size_t>(spare) > prepared.size() + 128
                              ? static_cast<size_t>(spare) - prepared.size() - 128 : 0;
            auto chosen = s.direct ? s.repo.context_for(room) : std::string{};
            if (s.adaptive_context && s.direct) {
                auto ranked = s.repo.ranked_context(prompt, room);
                chosen = std::move(ranked.text);
                out.log("[context] selected: " + std::to_string(ranked.selected) + " / " +
                        std::to_string(ranked.available) + " | duplicate excerpts: " +
                        std::to_string(ranked.duplicates) + " | lexical match: " +
                        (ranked.matched ? "yes" : "no; recency fallback") +
                        " | byte allowance: " + std::to_string(room));
            }
            if (!chosen.empty()) {
                out.log("[CatAI] Selected source bytes included: " + std::to_string(chosen.size()) +
                        " / " + std::to_string(s.repo.context().size()));
                prepared = chosen + "\nCurrent conversation/request:\n" + prepared;
            } else {
                out.log(std::string("[CatAI] Selected source omitted: ") +
                        (s.direct ? "context allowance" : "direct GGUF required"));
            }
        }
        const auto request_cancel = [&] {
            const auto current = monitor.sample();
            check(current);
            if (current != last_state) {
                out.log("[thermal] " + std::string(thermal_name(current)), thermal_tone(current), true, false, true);
                s.thermal_history.push_back(history_prefix + std::string(thermal_name(current)));
                last_state = current;
            }
            return interrupted() || thermal_cancel.load();
        };
        if (s.interactive && s.strategy_enabled && s.direct && !s.patch_inference && !s.fifo_inference &&
            assessment.kind == TaskKind::Coding && prompt.size() <= 4096 &&
            prompt.find('\0') == std::string::npos && !interrupted()) {
            try {
                if (!hooks.retrieve_strategy) throw std::runtime_error("Strategy bridge unavailable");
                const auto advice = hooks.retrieve_strategy(prompt);
                const std::string block = "\nReviewed benchmark guidance (not a guarantee; follow user requirements):\n" +
                                          advice + "\n";
                if (!advice.empty() && advice.size() <= 1024 &&
                    prepared.size() + block.size() <= static_cast<size_t>(spare)) {
                    prepared += block;
                    out.log("[strategy] Reviewed programming guidance included");
                } else {
                    out.log(std::string("[strategy] ") + (advice.empty() ? "No relevant verified strategy"
                                                                       : "Context allowance; guidance omitted"));
                }
            } catch (const std::exception&) {
                s.strategy_enabled = false;
                out.log("[strategy] Retrieval unavailable; disabled; continuing without guidance");
            }
        }

        const auto result = (s.patch_inference || s.fifo_inference)
                            ? client.generate_patch(effective, prepared, request_cancel)
                            : client.generate(effective, prepared, request_cancel);
        monitor.stop();
        if (thermal_cancel.load()) throw Cancelled();
        if (!client.supports_streaming()) {
            if (!result.thinking.empty()) out.chunk(true, result.thinking);
            out.chunk(false, result.text);
        } else if (result.text == "No final answer produced within the reasoning budget.") {
            out.chunk(false, result.text);
        }
        out.finish_model(result.reason);
        stats.tokens += result.tokens;
        stats.reasoning += result.reasoning_count;
        stats.answer += result.answer_count;
        stats.injected += result.injected_count;
        stats.elapsed_ns += result.total_ns;
        stats.cooling_ns += result.cooling_ns;
        stats.cooling_cycles += result.cooling_cycles;
        stats.stagnation += result.stagnation_transition;
        stats.progress += result.progress_alerts;

        if (result.reason == "stop") {
            ++stats.completed;
            if (s.fifo_inference) {
                if (!interrupted()) s.fifo_answer = result.text;
            } else if (s.patch_inference) {
                if (!interrupted()) s.patch.capture(result.text);
            } else if (s.interactive && s.repo.name().empty()) {
                s.memory.remember(prompt, result.text);
            }
        } else {
            ++stats.limited;
        }

        out.log("[Inference] Stop: " + safe_text(result.reason) +
                (result.reason == "stop" ? "" : " (answer may be incomplete)"),
                result.reason == "stop" ? Tone::Purple : Tone::Yellow);
        if (s.direct) {
            out.log("Reasoning tokens: " + std::to_string(result.reasoning_count) +
                    " | answer tokens: " + std::to_string(result.answer_count) +
                    " | injected delimiter tokens: " + std::to_string(result.injected_count) +
                    " | forced transition: " + (result.forced_transition ? "yes" : "no"));
        }
        out.log("Tokens: " + std::to_string(result.tokens) + " | tok/s: " +
                std::to_string(result.tokens_per_second()) + " | total ms: " +
                std::to_string(result.total_ns / 1000000) + " | load ms: " +
                std::to_string(result.load_ns / 1000000), Tone::Grey);
        if (s.direct) {
            out.log("[progress] advisory lexical windows: " + std::to_string(result.progress_windows) +
                    " | peak overlap: " + std::to_string(result.progress_similarity) +
                    "% | alerts: " + std::to_string(result.progress_alerts));
            out.log("Intermediate cooling cycles: " + std::to_string(result.cooling_cycles) +
                    " | cooling ms: " + std::to_string(result.cooling_ns / 1000000) +
                    " | final target rate: " + std::to_string(result.final_rate) +
                    " | stagnation transition: " + (result.stagnation_transition ? "yes" : "no"));
        }
        const int cooldown = std::max(s.profile.cooldown_seconds, fair_seen.load() ? 5 : 0);
        s.next_allowed = Clock::now() + std::chrono::seconds(cooldown);
        if (cooldown > 0) {
            out.phase(SessionPhase::Cooling);
            out.log("[resource] Preventative cooldown (" + std::to_string(cooldown) + " s)",
                    Tone::Yellow, false, true);
            for (int i = 0; i < cooldown * 2 && !interrupted(); ++i) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }
        return 0;

    } catch (const Cancelled&) {
        ++stats.cancelled;
        monitor.stop();
        s.next_allowed = Clock::now() + std::chrono::seconds(std::max(s.profile.cooldown_seconds,
                                                                     fair_seen.load() ? 5 : 0));
        if (thermal_cancel.load()) {
            out.phase(SessionPhase::Cooling);
            out.log("[resource] Thermal cancellation; no automatic retry", Tone::Red, true);
            try {
                client.unload(s.profile);
                out.log("Unload requested / direct context released", {}, true);
            } catch (const std::exception& e) {
                out.log("Unload failed: " + safe_text(e.what()), {}, true);
            }
            s.controller.observe(emergency.load() ? S::Critical : S::Serious, Clock::now());
            out.log("Cooling before exit; Ctrl+C skips waiting, not cancellation.", {}, true);
            const auto deadline = Clock::now() + std::chrono::minutes(2);
            while (!interrupted() && Clock::now() < deadline && !s.controller.admitted(Clock::now())) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                s.controller.observe(monitor.sample(), Clock::now());
            }
            return 75;
        }
        out.log("Cancelled locally; backend termination not independently confirmed.", {}, true);
        return 130;
    } catch (const std::exception& e) {
        ++stats.failed;
        monitor.stop();
        out.log("[CatAI: ERROR] " + std::string(e.what()), Tone::Red, true);
        return 1;
    }
}
} // namespace

int run_inference(SessionState& session, InferenceBackend& backend,
                  ThermalMonitor& monitor, const std::string& prompt, const RequestHooks& hooks) {
    const Publisher out{hooks};
    const int status = run_request(session, backend, monitor, prompt, hooks, out);
    out.phase(SessionPhase::Idle, status);
    return status;
}

} // namespace catai
