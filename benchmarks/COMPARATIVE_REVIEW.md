# P0-010.7E comparative review rubric

This pilot evaluates ordinary generated C++ answers, not the pinned repair fixtures. Review the actual code (not its explanation). Use pass only when supported by the source, fail when a defect is identifiable, unknown when inconclusive or inapplicable. No generated candidate is executed. A review pass is not a verified solution.

| Criterion | Review target |
|---|---|
| lock_type | Correct lock type for each condition-variable wait; lock can be released and reacquired. |
| readiness_predicate | Consumer waits until data is available or closed; no access to empty container. For bounded producer also check capacity or closure. |
| shared_state_lock | All accesses to queue, closure and related state consistently synchronized. |
| drain_after_close | Consumers receive all queued items before termination; example does not abandon pending work. |
| reject_after_close | Send/push rejects closed state atomically with mutation. |
| wake_consumers | Closure wakes all blocked consumers and permits termination when drained. |
| termination_result | Termination is unambiguous; no collision with legal data and no pointer equality for exception text. |
| const_correctness | Const observers do not lock non-mutable member mutexes. |
| headers_and_api | Required headers, valid standard API calls, consistent types and interfaces. |
| thread_lifetime | Example joins workers before shared objects are destroyed. |
| capacity_bound | Buffer enforces positive capacity and never exceeds it. |
| wake_producers | Pop signals space; closure wakes all waiting producers and rejects their pushes. |

Compare A versus C within the same task; B versus A/C is meaningful as a distinct strategy treatment only for FIFO. For source-review summaries, any failed criterion means fail, otherwise any unknown means unknown, otherwise pass. Inspect task-level records rather than treating pooled task outcomes as independent observations. A single pilot cannot establish a reliable performance improvement. Keep the same inference settings, record exact GGUF hash and settings separately, use fresh sessions, and record the reported inference duration (including cooling) rather than manually timing. Cooling cycles and tokens are proxies, not measured energy. Cost per verified solution remains unavailable until independent candidate verification is implemented. Do not confuse fixed-fixture results from earlier milestones with new candidate results.
