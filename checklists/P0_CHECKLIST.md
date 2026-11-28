# CatAI P0 checklist
- [x] P0-001 Project initialisation and native macOS acceptance (5/5)
- [x] P0-002.01 HTTP/JSON dependencies (libcurl/json-c)
- [x] P0-002.02 Backend interface
- [x] P0-002.03 Ollama HTTP client, local endpoint only
- [x] P0-002.04 Connectivity check and model discovery
- [x] P0-002.05 Profile option mapping, Advanced Eco default
- [x] P0-002.06 Single-request inference and metrics
- [x] P0-002.07 Client cancellation and unload request
- [x] P0-002.08 ANSI colour and no-colour mode
- [x] P0-002.09 Linux regression and mock HTTP tests
- [x] P0-002.10 Native macOS / live Ollama inference acceptance (7/7)
- [ ] P0-002.11 Live server-side cancellation verification
- [x] P0-003.01 Abstract thermal provider and native Objective-C++ implementation
- [x] P0-003.02 Continuous polling and transition diagnostics
- [x] P0-003.03 Coloured thermal states and unavailable fallback
- [x] P0-003.04 Deterministic transition tests and Linux regression
- [ ] P0-003.05 Native macOS acceptance
- [x] P0-004.01 Resource controller and deterministic policy
- [x] P0-004.02 Admission and reduced budget mapping
- [x] P0-004.03 Thermal cancellation latch and unload attempt
- [x] P0-004.04 Process-local cooldown and recovery hysteresis
- [x] P0-004.05 Coloured resource diagnostics
- [x] P0-004.06 Deterministic policy test, Linux regression and mock HTTP
- [ ] P0-004.07 Native macOS and live cancellation acceptance
- [ ] P0-004.08 End-to-end simulated thermal cancellation and cross-request recovery persistence (interactive stage)
- [ ] P0-005 Interactive streaming and syntax highlighting
- [ ] P0-006 OpenShell capability isolation (before model-directed tools)
- [ ] P0-007 Conversation history
- [ ] P0-008 User-authorised source file context
- [ ] P0-009 Active thermal and quality benchmarks
- [x] P0-004A.01 CPU-only experimental profile and request mapping
- [x] P0-004A.02 Preventative post-request cooldown
- [x] P0-004A.03 Linux profile and regression validation (12/12)
- [ ] P0-004A.04 Native active-power and thermal comparison
- [ ] P0-004A.05 Evaluate direct backend for actual token pacing if needed

## P0-004B — Hybrid execution (experimental)
- [x] Profile, GPU layer override, request mapping and validation.
- [x] Linux regression (17/17), existing mock HTTP (4/4).
- [ ] Native macOS regression and actual backend allocation.
- [ ] Compare inference speed, physical warmth and active power with Eco/Cool.

## P0-004C — Direct inference and compute pacing (experimental)
- [x] Optional backend source and CMake selection.
- [x] Rate validation, timing and cancellation tests; Linux Ollama regression (19/19).
- [ ] Compile direct backend against installed llama.cpp on macOS.
- [ ] Validate real DeepSeek R1 14B inference, Metal offload and cancellation.
- [ ] Benchmark 15 and 10 t/s for thermal comfort and answer quality.


## P0-004C.1 — Terminal presentation

Reasoning is displayed separately by default after inference completes; `--hide-thinking` suppresses it and `--show-thinking` enables it. The direct backend suppresses verbose native diagnostics while retaining warnings/errors. Startup prints backend and target rate before generation. Owner reported direct generation 14.892165 t/s, 791 tokens, 63912 ms total, 10433 ms load; startup header missing. Native presentation fix and sustained thermal performance require owner validation.

## P0-005 — Interactive terminal
- [x] Persistent prompt loop and local command registry.
- [x] Direct-backend stream splitter and renderer; basic fenced-code highlighting and output sanitisation.
- [x] Direct model reuse source, persistent resource-controller state and cooldown.
- [x] Linux regression and mock HTTP checks.
- [ ] Native direct backend build, live output, cache reuse and cancellation acceptance.
- [ ] End-to-end simulated thermal cancellation across interactive requests.
- [ ] Ollama streaming (optional), richer Markdown rendering.
- [ ] P0-007 conversation context/history.
- [ ] P0-006 OpenShell fail-closed permission boundary before model-directed file/command access.

## P0-005.1 — Adaptive reasoning and token budgets
- [x] Typed modes and bounded manual overrides.
- [x] Experimental direct-backend reasoning termination and per-phase token accounting.
- [x] Stop reasons, status and session report.
- [x] Linux CTest 23/23 and mock HTTP 8/8.
- [ ] Native direct backend build, real-model transition and answer completeness tests.
- [ ] Context memory and sustained thermal validation.
- [ ] Live token counter, report export and extended mid-inference cooling (future).

## P0-005.2
- [x] Continuous inference interval and intermediate cooldown implementation
- [x] Adaptive rate policy and exact-token stagnation heuristic
- [x] Configurable controls, sampled thermal history and report export
- [x] Linux regression and mock HTTP checks
- [ ] Native Metal compilation and sustained inference acceptance
- [ ] Validate real-model stagnation transitions and physical warmth

## P0-005.3
- [x] Independent comfort profile registry and balanced default.
- [x] Interactive comfort selection and manual override tracking.
- [x] Unprivileged CPU time and peak RSS diagnostics.
- [x] Linux CTest 25/25; mock HTTP 8/8.
- [ ] Native direct backend acceptance and physical comfort checks.
- [ ] Actual hardware power telemetry and adaptive rest duration.

## P0-009 — Bounded recursive feedback (after security and repository awareness)
- [ ] Candidate and revision state, typed verifier results.
- [ ] Sandbox compiler/test adapters, explicit workspace approval.
- [ ] Bounded retry, time/token limits and thermal cancellation.
- [ ] No-progress detection, last verified candidate retention.
- [ ] Deterministic failure-to-fix benchmarks and regression evidence.

## P0-006 — Security boundary
- [x] P0-006A default-deny capability declarations and locked diagnostics.
- [x] P0-006A policy template, operator smoke probe and canonical command reference.
- [x] Linux regression 26/26 and mock HTTP 8/8.
- [ ] P0-006B local gateway and effective policy acceptance on Mac.
- [ ] Synthetic host isolation, path/symlink escape, egress and resource limit tests.
- [ ] Typed broker, explicit workspace authorisation, bounded execution and failure-closed tests.
- [ ] Native build acceptance. No model tools until all security gates pass.

## P0-006B — launcher and preliminary acceptance tooling
- `bash start.sh` launches the existing native direct backend with Balanced defaults, using local Ollama model metadata or `CATAI_GGUF` (absolute readable path). No builds, downloads or gateway startup.
- `bash scripts/openshell_acceptance.sh catai-probe` extends the operator smoke probe with symlink/traversal write-denial checks. These may be denied by Unix permissions alone and are not proof of isolation. All capabilities remain locked; live Mac gateway, effective policy, readable canary, controlled network tests, host isolation, resource limits and failure-closed tests are outstanding.

## P0-007A compact memory
- [x] Bounded turn and byte retention; no raw reasoning
- [x] Deterministic excerpts and context allowance
- [x] Interactive memory controls and command reference
- [x] Linux unit and mock HTTP history tests
- [ ] Native GGUF recall and memory/thermal measurements
- [x] Explicit opt-in compressed session save/load (P0-007B)

## P0-007B compressed persistence
- [x] Explicit owner-only compressed save/load, bounded decode, validation and command reference
- [x] Linux regression 30/30; mock HTTP 9/9
- [ ] Native build, recall and saved session restore
- [ ] KV-cache optimisation and semantic relevance selection (separate work)

## P0-008B — bounded discovery
- [x] Path index and bounded tree/list search.
- [x] Literal source search and line-range reads.
- [x] Multi-excerpt context with shared byte ceiling.
- [x] HEAD-only Git branch inspection.
- [x] Linux regression and command-dispatch checks.
- [ ] Native macOS regression and direct-GGUF context acceptance.
- [ ] Working-tree changes inspection (deferred; no Git subprocess in this increment).
- [ ] P0-008C OpenShell-enforced repository imports and remaining broker security tests.

### P0-009C.1 correction controller
- [x] Task, target and candidate lineage
- [x] Snapshot-bound diagnostic feedback and stale-source rejection
- [x] Two-attempt budget and repeated-source detection
- [x] Operator-stepped correction command and reset/cancel
- [x] Offline regression tests (Linux non-llama)
- [ ] Native macOS build and interactive baseline verification
- [ ] Live genuine model correction benchmark
- [ ] P0-009C.2 orchestration and full security acceptance

### P0-009C.5 correction integrity
- [x] Classify no-change proposals and show both source SHA-256 hashes.
- [x] Retain the original task, failed fingerprint and diagnostics after recoverable proposal rejection.
- [x] Preserve the two-attempt budget and reject previously failed exact source combinations before upload.
- [x] Prioritise the first located compiler error and include bounded failed-input history in the correction prompt.
- [x] Regression coverage for rejection, lineage, repeat detection and hash reporting.
- [ ] Native Metal/OpenShell end-to-end correction benchmark.
- [ ] Full sandbox security acceptance, runtime authorisation and cancellation enforcement (unchanged).

## P0-010.1 — Task complexity classification

- [x] Typed task and complexity categories.
- [x] Bounded deterministic classification and conservative fallback.
- [x] Trusted patch/repair category routing.
- [x] Advisory-only reporting and `/classify` preview.
- [x] Unit and command regression fixtures.
- [ ] Native task classification acceptance.
- [ ] Accuracy comparison and adaptive budget activation (P0-010.2).
