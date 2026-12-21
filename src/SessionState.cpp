#include "catai/SessionState.hpp"

#include <ostream>
#include <sys/resource.h>

namespace catai {

void SessionState::reset_fifo() {
    fifo_prompt.clear();
    fifo_evidence.clear();
    fifo_answer.clear();
    fifo_status = "none";
    fifo_attempts = 0;
}

void write_process_usage(std::ostream& out) {
    struct rusage u{};
    if (getrusage(RUSAGE_SELF, &u) != 0) {
        out << "Process usage unavailable\n";
        return;
    }
    out << "Process CPU seconds (lifetime): user "
        << u.ru_utime.tv_sec + u.ru_utime.tv_usec / 1e6
        << " | system " << u.ru_stime.tv_sec + u.ru_stime.tv_usec / 1e6 << '\n';
#ifdef __APPLE__
    out << "Peak process RSS bytes: " << u.ru_maxrss << '\n';
#else
    out << "Peak process RSS KiB: " << u.ru_maxrss << '\n';
#endif
    out << "CPU/GPU watts, energy and physical temperature: not measured.\n";
}

void SessionState::write_report(std::ostream& out) const {
    const auto& s = statistics;
    out << "Session | requests: " << s.requests << " | complete: " << s.completed
        << " | limited: " << s.limited << " | cancelled: " << s.cancelled
        << " | failed: " << s.failed << "\nGenerated tokens: " << s.tokens
        << " | reasoning: " << s.reasoning << " | answer: " << s.answer
        << " | injected: " << s.injected << " | inference ms: " << s.elapsed_ns / 1000000 << '\n';
    if (!direct) out << "Reasoning/answer split unavailable for Ollama.\n";
    out << "Intermediate cooling cycles: " << s.cooling_cycles
        << " | cooling ms: " << s.cooling_ns / 1000000
        << " | stagnation transitions: " << s.stagnation
        << " | lexical progress alerts: " << s.progress
        << "\nToken totals exclude cancelled/failed requests.\n";
    if (direct) {
        out << "Current comfort: " << comfort_mode << " | rate: " << rate
            << " | work: " << profile.interval_seconds
            << " | rest: " << profile.cooling_seconds << '\n';
    }
    write_process_usage(out);
}

} // namespace catai
