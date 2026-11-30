# Status — 2026-11-27

- P0-001: owner validated 5/5 native macOS tests (0.32 s).
- P0-002: owner validated 7/7 native macOS tests, discovery of 10 models and live Advanced Eco inference: 561 generated tokens, 26.080980 tokens/s, total 29657 ms, load 7837 ms. Live server-side cancellation remains unverified.
- P0-003: thermal monitoring implemented. Linux regression 9/9 and mock HTTP 4/4 passed. Owner demonstrated native NOMINAL throughout a live request: 612 tokens, 26.410458 tokens/s, total 30109 ms, load 6831 ms. Native 9-test result not explicitly reported.
- P0-004: resource policy, admission, cancellation latch, best-effort unload and process-local cooldown implemented. Linux 10/10 CTest and 4/4 mock HTTP checks passed. Native acceptance and live thermal-triggered backend termination unverified.

Advanced Eco remains the default. Thermal monitoring now informs resource policy; it does not measure degrees Celsius or watts or impose a hardware power cap. On non-macOS systems the provider reports unavailable. No full syntax highlighting yet.

- P0-004: owner reported 10/10 native tests (0.58 s), live NOMINAL inference at 26.462464 tokens/s (468 tokens, 18564 ms total, 778 ms load); physical laptop warmth remains a concern. Live thermal cancellation unverified.
- P0-004A: optional CPU-only Advanced Cool profile, smaller batch, nominal token budget preserved and successful-request cooldown. Linux 12/12 CTest and existing 4/4 mock HTTP checks passed. Native backend allocation, cooling benefit and sustained performance unverified. Precise token pacing not implemented.
- P0-004A owner live result: 680 tokens, 6.119649 tokens/s, 124029 ms total, 11398 ms load, NOMINAL, 10 s cooldown; owner reports laptop noticeably cooler. Actual CPU allocation and energy not verified.
- P0-004B: experimental hybrid profile requests 16 GPU layers, configurable 1–48. Linux 17/17 CTest and existing 4/4 mock HTTP tests passed. Actual offload, speed and warmth require macOS validation.

## P0-004C — Experimental implementation
- Added optional direct llama.cpp backend, synchronized decode pacing, rate CLI, and cooperative cancellation.
- Linux build without llama.cpp: 19/19 CTest passes. Optional backend not compiled here; no direct inference or thermal results claimed.
- Prior owner observations: CPU-only requested 6.12 t/s, noticeably cooler; 16 GPU layers requested 8.48 t/s, warm; both nominal. Actual allocation and active energy not verified.
- Native direct backend acceptance, Metal allocation, sustained thermal comparison and reasoning-format verification remain open.


## P0-004C.1 — Terminal presentation

Reasoning is displayed separately by default after inference completes; `--hide-thinking` suppresses it and `--show-thinking` enables it. The direct backend suppresses verbose native diagnostics while retaining warnings/errors. Startup prints backend and target rate before generation. Owner reported direct generation 14.892165 t/s, 791 tokens, 63912 ms total, 10433 ms load; startup header missing. Native presentation fix and sustained thermal performance require owner validation.

## P0-005 — Interactive terminal (v0.5.0)
- Owner reported P0-004C.1 live Mac inference: 642 tokens at 14.894581 t/s, total 45754 ms, load 2540 ms, NOMINAL, laptop cold. Header and reasoning visible.
- Interactive prompt loop, local commands, live direct-backend reasoning/answer splitter, basic fenced code highlighting, sanitisation, direct model reuse, process-local cooldown persistence implemented.
- Linux Ollama-only build: 22/22 CTest, 8/8 mock HTTP checks (including interactive session). Optional direct backend not compiled here; native streaming and model reuse acceptance pending.
- Ollama remains buffered; prompts independent; no full Markdown renderer, persistent conversation history or OpenShell integration. No model-directed filesystem or shell capabilities. Native process not sandboxed.
- Thermal transition diagnostics during generation are reported from the request thread; no idle thermal watchdog or memory-pressure unloading yet. End-to-end thermal cancellation validation and sustained performance remain open.

## P0-005.1 — Adaptive reasoning and token budgets (v0.5.1)
- Owner reported P0-005 interactive prompt working, but the 1024-token cap truncated a coding task; laptop became lukewarm during longer generation.
- Direct backend defaults to Balanced (512 reasoning / 4096 answer / 8192 context). Four typed modes, total/context overrides, explicit finish reasons, phase counts, forced reasoning delimiter injection and session report implemented. Thermal restrictions remain authoritative; reduced total/context capacity proportionally reduces effective reasoning allowance. Injected delimiter tokens are counted separately from sampled tokens.
- Linux Ollama-only CTest 23/23; mock HTTP 8/8. Direct llama.cpp build, actual transitions, output quality, memory and sustained thermal behaviour pending native acceptance. No claim of live token counter, saved reports or periodic mid-inference cooling. No new filesystem or shell tools; OpenShell remains planned.

## P0-005.2 — implemented, native acceptance pending
Linux default build: 24/24 CTest, 8/8 mock HTTP checks. Adaptive policy and repetition detector tested with synthetic inputs. Direct llama.cpp compilation, actual pauses, model transition quality, sustained physical warmth and energy measurements pending on macOS. Thermal history is sampled, not continuous temperature telemetry.

## P0-005.3
Linux CTest 25/25 and mock HTTP 8/8 passed. Native direct GGUF build and comfort switching remain to be validated. Actual hardware watts/temperature and adaptive rest duration are outstanding. The 20/15/10 policy was subjectively successful in one prior run; not a measured thermal guarantee.

## Planned P0-009: bounded recursive verification
Generate candidate -> sandbox compile -> deterministic tests -> structured diagnostics -> revise -> retest. Retain last verified candidate; stop on success, cancellation, thermal refusal, no progress, or iteration/token/time caps. Proposed initial cap: two revisions after initial generation. No autonomous repository edits or execution before OpenShell capability boundary and explicit workspace approval. Text-only self-review is distinct from externally verified feedback and does not prove correctness.

## P0-006A
- Linux CTest 26/26 and mock HTTP 8/8 passed (llama.cpp disabled).
- Default-deny capability declarations and locked diagnostics implemented.
- Policy template and operator-only synthetic smoke probe supplied; actual OpenShell installation, effective isolation and native Mac build not validated.
- P0-006B: runtime acceptance, trusted broker, bounded typed actions and denial tests before workspace access.

## P0-006B — launcher and preliminary acceptance tooling
- `bash start.sh` launches the existing native direct backend with Balanced defaults, using local Ollama model metadata or `CATAI_GGUF` (absolute readable path). No builds, downloads or gateway startup.
- `bash scripts/openshell_acceptance.sh catai-probe` extends the operator smoke probe with symlink/traversal write-denial checks. These may be denied by Unix permissions alone and are not proof of isolation. All capabilities remain locked; live Mac gateway, effective policy, readable canary, controlled network tests, host isolation, resource limits and failure-closed tests are outstanding.

Linux regression: 27/27; mock HTTP: 8/8. Launcher tested with mock Ollama and executable, including paths with spaces and failure cases. Live native launcher and sandbox remain untested. Binary version remains 0.6.0/P0-006A because this update changes operator scripts and documentation only.

## P0-006C — Operator diagnostic broker (first increment)
Owner live evidence: catai-probe Ready, UID 1000, preliminary filesystem denial checks passed, synthetic host canary absent, outbound TCP to 1.1.1.1:443 permission denied, guest 2 CPUs, MemTotal 2036904 kB, zero swap. Guest process limits remain permissive; no cgroup ceilings visible. These are scoped smoke checks, not complete isolation certification.
- Fixed operator diagnostics, synchronous scheduling, host capture/deadline limits, session lock on failure, bounded audit export implemented. Model tools always denied.
- Remaining: native compilation, live diagnostic and disconnect tests, independent filesystem/network policy verification, trusted sandbox identity/policy binding, actual process limits and remote cancellation, compilation and recursive feedback.

## P0-007A — Compact conversation memory

Linux regression 29/29; mock HTTP 8/8 including verification that the next prompt receives previous user and answer but not reasoning. Bounded RAM retention, loss-marked excerpts, oldest-first eviction and clear/off commands implemented. Native GGUF recall, resource measurements, lossless session persistence and semantic compression remain pending. Model tools remain locked; gateway failure and process-limit acceptance outstanding.

## P0-007B — Explicit compressed session persistence

Linux Debug CTest 30/30, mock HTTP 9/9 including save/restore across independent processes. zlib-compressed bounded excerpts, validated names and data sizes, owner-only storage, no overwrite, symlink rejection and transactional in-memory replacement. No new inference or change to security/thermal configuration. Native macOS direct backend and real model recall remain pending. Compression does not reduce model weights or KV cache memory; storage is not encrypted. Existing broker indentation compiler warning remains.

### P0-007B.1 — Input handling
Use `/paste`, enter multiple lines, then enter `/end` on its own line to submit one prompt. `/cancel` discards the paste. Maximum paste payload: 32 KiB; actual inference context limits still apply. Commands outside paste mode accept surrounding spaces, tabs and CRLF. Enter each operator command separately after `You >` appears. Startup banner: `CatAI 0.7.1 | P0-007B.1`. Session save/load remains local, explicit, and never delegated to the model. Native acceptance pending.

## P0-007B.2 — Output provenance

Model response header: blue, explicitly unverified. Reasoning: grey. Local session save/load/clear and report/audit save confirmations: green `[CatAI: SUCCESS]`; local errors: red `[CatAI: ERROR]`. Inference completion: purple, not a verified action. `/color off` retains text labels. Code syntax colours remain unchanged. These labels distinguish application events from model claims; they are not a security boundary.

## P0-008A — operator-selected repository excerpts
Linux non-llama build: 32 regression tests passed. Native macOS and real-model context validation pending. No model file capabilities granted. No Git tree/index/status commands in this increment. Read-only native operator bridge is not OpenShell enforcement. Test only synthetic/non-confidential source initially.

### P0-008B — implemented, native acceptance pending
- Retained Apple libc++ portability fix (`const auto&` filesystem iterator).
- Added bounded path index, flat tree, literal filename/text search, HEAD-only branch inspection, range reads and bounded multi-excerpt context.
- All new commands are explicit operator-only; no model-directed tools enabled. No Git process or working-tree change inspection in this increment.
- Linux default-backend regression suite: 34 tests (including two new repository tests). Native Metal and macOS testing pending. Limits are payload/scan bounds, not whole-process memory guarantees.

## P0-008C.1 — Sandbox source transport probe (0.8.2)

`/repo sandbox probe` closes any active repository, clears active conversation memory, and requests a fixed synthetic header from the existing disposable `catai-probe` OpenShell sandbox. The fixed remote operation creates a private temporary directory under `/sandbox`, writes a synthetic header, reads it, and removes the temporary files on normal exit. The broker requires the exact expected output and locks diagnostics on failure. Output is limited to 2 KiB, with a 15-second remote timeout and 20-second local deadline. Source context is labelled untrusted and follows the existing context allowance. The command does not run inference. `/repo context` shows the excerpt; `/repo close` clears it. Session saving is blocked while this context is active. `/audit` records the operation. No host repository is copied or mounted. No arbitrary remote path, model-directed access, or compilation is enabled. Live sandbox execution and cleanup after interruption require macOS acceptance; this is a transport probe, not complete sandbox repository support.

## P0-008C.2 — Controlled source snapshot import

Three offline Python tests passed (bounded safe source snapshot, simulated upload/checksum, rejection of wrong checksum). Native OpenShell upload acceptance pending. Existing 0.8.2 inference binary unchanged; no C++ regression rerun for script-only amendment. Manual gateway/policy review remains mandatory; no automatic attestation, no remote cleanup guarantee, no model-directed tools. Captured CLI output is checked after collection, not streaming-bounded. Only two non-confidential CatAI headers supported. No MAHQ transfer.

## P0-009A.1 — structured amendment foundation
- Implemented strict JSON schema, original SHA-256 and exact source matching, escaped diff review, explicit approval, fresh candidate import.
- 10 offline patch tests and 3 import tests passed.
- Pending: live patch transfer, integrated interactive commands, structured model output capture, audit integration, remote policy attestation, per-process limits, compilation and recursive feedback. Existing C++ regression suite not rerun for this script-only increment.

## P0-009A.2 — Interactive patch proposal capture (0.9.0)

- [x] Fixed local inference proposal request; no history injected.
- [x] Bounded in-memory pending proposal, operator command dispatch and explicit review.
- [x] Reuse Python schema/checksum/diff validation; both-file review fingerprint.
- [x] Explicit `PATCH` approval; candidate upload only, no native source writes.
- [x] Fixed executable bridge, bounded time/output and audit events; failure locks diagnostics.
- [x] Root COMMANDS.md updated.
- [x] Linux non-llama C++ build: 37/37 CTest; mock HTTP: 10/10; offline Python tests: 22/22 (9 bridge + 10 patch + 3 import).
- [ ] Native macOS direct GGUF build and actual model JSON capture.
- [ ] Live interactive OpenShell validate/apply acceptance.
- [ ] Automatic effective-policy attestation, remote cancellation/cleanup, per-process resource enforcement.
- [ ] P0-009B sandbox compilation and tests.
- [ ] P0-009C bounded recursive diagnostics and correction.

No change to the inference thermal defaults. Native repository writes and model-directed execution remain locked. The operator must review policy and diff; a successful transfer is not proof of code correctness.

## P0-009B.1 — Compile-time verification

- Implemented: fixed operator-only compiler harness, checksum-bound approval, fresh staging, bounded capture, guest resource limits, no host fallback.
- Offline: 5 compiler tests (including local trusted harness syntax compilation); 22 existing Python patch/import/bridge tests passed.
- Pending: live OpenShell compiler availability, resource limit application, cancellation and cleanup, policy attestation, real candidate compilation, runtime tests and interactive integration. Existing C++ suite not rerun for this script-only change. Model execution remains locked.

P0-009B.1-dev: fixed development sandbox routing for Python import/patch/compiler; native probe diagnostics unchanged. Fresh import and live policy/compile acceptance required.

## P0-009B.2
Fixed pinned-source runtime harness implemented. Offline Linux tests exercise baseline, compile failure, behavioral failure, timeout and original source preservation. Live OpenShell acceptance pending. Model-generated executable execution remains locked pending full security acceptance. Resource-limit enforcement and remote cleanup on disconnect remain unverified.

## P0-009B.3 — Interactive verification
Linux build without llama.cpp: 38/38 CTest passes; Python suites 40 cases, 39 passed and one platform skip. Operator reported previous regression acceptance passed. New bridge tests use mocked guest transport. Live macOS/Metal and OpenShell interactive verification remain untested. Runtime restricted to exact pinned baseline; compiler-only checks for candidates. No automatic policy attestation, complete remote cancellation guarantee or recursive correction. Bridge errors lock diagnostics; compiler exit 1 with start marker and no completion is retained as compile-failed, not a success. Historical result does not attest current source.

## P0-009C.1 — Operator-stepped correction (0.9.2)
Implemented in-memory task/target/candidate lineage, two-attempt budget, previously attempted source-hash detection, snapshot-bound compiler diagnostics, repair prompt and interactive commands. Both source hashes are rechecked on repair prepare/validate/apply. Compiler exit marker and source diagnostic matching reduce misclassification of transport/infrastructure failures. Linux non-llama Debug CTest: 40/40 passed. Python: 43 cases, 42 passed, one platform skip. No change to thermal settings or runtime permissions. Native interactive verification and real model correction remain untested. Fully automated correction orchestration, behavioural candidate verification, and complete sandbox security acceptance remain outstanding.

## P0-009C.2 — bounded correction orchestration (0.9.3)
`/repair run` chains existing repair, validation, approved application and approved compilation handlers. Maximum two attempts per lineage. No runtime execution or native writes. Full live model correction and remote cancellation remain unverified.

## P0-009C.4 — grammar-constrained amendments (0.9.4)

41/41 C++ core tests passed on Linux with CATAI_LLAMA=OFF, including boundary tests; Python discovery: 46 tests, 45 passed and one macOS-specific skip. Pinned Comfort.hpp and Profile.hpp hashes unchanged. The optional llama.cpp source was amended but not compiled or executed here because its dependency is unavailable. Native sampler grammar parsing, escaped source generation, natural/forced transitions and end-to-end repair remain live acceptance requirements. Existing security locks and thermal configuration unchanged. No repository publication or commit performed in this environment; the operator's local Git history is not included in the archive.

## P0-009C.5 — Correction integrity (0.9.5)

- No-change classification with exact byte hashes; normal review still displays hashes.
- Preserve failed source token and diagnostics across recoverable rejection; explicit discard required; no retry budget replenishment.
- Bounded failed input history and first-error heuristic for repair prompt; no semantic strategy classifier.
- Existing source fixtures, grammar sampler, thermal controls and runtime lock unchanged.
- Live native Metal/OpenShell repair benchmark remains outstanding; full security acceptance remains outstanding.

A correction that recreates an exact previously failed two-file hash combination is rejected during validation, before upload. This detects byte-identical regressions, not semantically equivalent solutions.

Development validation: 41/41 CTest checks passed (Linux, optional llama.cpp backend disabled); Python unittest discovery ran 49 tests, 48 passed and 1 macOS-only test skipped; 10/10 mock HTTP checks passed after correcting an outdated version-banner expectation. Native llama.cpp/Metal and real OpenShell were not available for this build.

## P0-009C.6 — Controlled fault injection (0.9.6)

Fixed, pinned two-header benchmark preparation integrated with existing patch approval and repair lineage. No model inference is used to inject the defect. No runtime permission or thermal changes. Native live benchmark pending.

Development validation: Linux CATAI_LLAMA=OFF Debug build, 41/41 CTest checks passed; Python discovery 54 tests, 53 passed and 1 macOS-specific skip. Actual native compiler fixture checks cover the intentional misspelling, corrected function, wrong return value, and missing function. Fixed benchmark compile-time checks are injected by the trusted compile harness, not the model. Live native GGUF/Metal and OpenShell repair benchmark pending.

## P0-010.1 — Advisory task classification

- Owner reports successful v0.9.6 live recursive feedback benchmark; exact token metrics not supplied.
- Deterministic bounded keyword classifier and trusted patch/repair dispatch classification implemented. No budget mutation, no additional inference or permissions.
- Native classification and accuracy comparison pending; adaptive allocation deferred to P0-010.2.

- Linux CTest: 43/43; Python: 53 passed, one platform skip. Optional direct llama.cpp backend not built.

## P0-010.2 (v0.10.1)
Opt-in adaptive reasoning caps for simple conversation (256/1024) and source explanation (512/2048); coding and uncertain tasks retain existing profile. Native GGUF acceptance pending. No new runtime execution permission.

## P0-010.3 (v0.10.2)
- Bounded advisory lexical repetition telemetry, integrated with reasoning stream; no new stopping policy.
- Linux core regression: 45 tests passed. Native llama.cpp/Metal integration pending.
- Fixed 40-word windows, four-window history, two consecutive overlaps >=60% trigger an alert.
- No change to thermal, patch, repair, or sandbox policies. Semantic repetition and code correctness are not certified by this signal.

## P0-010.4 — Adaptive context selection
- Linux Debug build without llama.cpp: 46/46 CTest passed; Python 54 tests, one platform skip; interactive status/on/preview smoke check passed with zero requests.
- Opt-in only; case-insensitive identifier scoring, exact duplicate removal, whole-excerpt byte ceiling and recency fallback. Native direct GGUF acceptance and quality benchmarks pending. No semantic retrieval or actual token counting introduced. Patch/repair path unchanged; pinned headers retain original SHA-256 values.

## P0-010.5 — Independent FIFO benchmark
- Fixed C++20 API: bool enqueue(int), optional<int> dequeue(), void close().
- Six behavioural checks covering order/drain, post-close rejection, negative data, repeated close, consumer wake and concurrent delivery.
- Fixed compile-error and behavior-error fixtures; six offline Python tests passed.
- Remote execution of pinned fixtures only; native OpenShell acceptance pending. Generated candidates remain locked. Concurrent delivery test is a finite stress test, not proof of race freedom; wake test is scheduling-sensitive.

## P0-010.6A — Restricted behavioural correction

- Added scripts/fifo_repair.py and seven regression tests.
- Evidence includes SHA-256 of source and harness, exit code and independent test labels; unverified evidence aborts.
- Two proposals maximum; repeated failed source and all unreviewed source rejected. Exact reference equality selects the existing pinned baseline fixture, never executes model-supplied text.
- Offline Python: 67 tests, 66 passed, one skipped, including seven new tests. Live inference and OpenShell pending. Native automatic integration and arbitrary executable security acceptance remain outstanding.

## P0-010.6B — v0.10.5

P0-010.6A live restricted correction reported passed by operator. Native FIFO bridge and command dispatch implemented. Linux C++ suite 47/47 (optional llama.cpp disabled); Python 74 tests, 73 passed and one skipped; seven new bridge tests. Actual offline pinned failure/review/baseline workflow passed with supplied known correction. Native Metal inference and OpenShell end-to-end acceptance pending. Two attempts per session, explicit FIFO and VERIFY approvals, pinned execution only. No general behavioural repair claim. Rejected attempts need operator to invoke /repair run again.

## P0-010.7A — Persistent strategy memory

Added opt-in local evidence store and deterministic retrieval for one reviewed FIFO strategy. Fresh failing and passing pinned fixture outcomes gate storage; hashes and exact expected results checked on load. Atomic private file writes and idempotent storage. Advice is developer-reviewed, not model-generated. 9/9 new tests passed; Python discovery 83 tests, 1 skipped, 82 passed on Linux including actual offline fixed fixture compilation/execution. C++ unchanged (v0.10.5), not rebuilt. Native P0-010.6B live acceptance remains pending; live OpenShell memory learn and restart retrieval pending. No automatic prompt injection, general strategy learning, authenticated evidence storage or arbitrary candidate execution. Local owner can edit/forge the store; exact schema validation is not cryptographic attestation. P0-010.7B will integrate retrieval and promotion into native commands after acceptance.

## P0-010.7B — Native strategy retrieval and approved retention

Implemented v0.10.6. Reuses the private local JSON bridge with a separate broker instance for strategy operations. Opt-in ordinary local GGUF coding prompt augmentation, no augmentation of patch or FIFO repair prompts. Retention requires an active verified FIFO repair and explicit LEARN approval, plus exact equality of failure and success evidence to the pinned expected records. No model-provided advice is persisted. Existing store format remains compatible.

Validation: Linux Debug build with optional llama.cpp disabled; CTest 48/48 passed; Python unittest discovery 90 tests, 89 passed and one platform skip. Seven new bridge tests cover real fixed-fixture evidence, missing store, unrelated query, tampering, duplicates, unknown operation and status. Native command test covers unsupported backend, disabling retrieval and rejection of learning without verified repair. Live GGUF/Metal retrieval and native OpenShell repair-to-retention still pending. Local evidence consistency is not cryptographic attestation; exact pinned FIFO strategy only. Technical constraint memory is deferred to P0-010.7C. No new execution permissions or model weight changes.

## P0-010.7C — v0.10.7

Added separate private technical constraint store and local fixed C++20 positive/negative syntax probes for condition_variable::wait lock type. Actual positive and negative compilation outcomes validated, with negative diagnostic matching wait, lock_guard, unique_lock. Both reviewed advice records can be retrieved through existing native strategy bridge; FIFO store unchanged. No model text compiled or executed. Linux CTest 48/48 passed (llama.cpp disabled); Python 99 tests, 98 passed and one platform skip, including nine new technical tests. Native Metal acceptance pending. Local compiler is trusted and invoked from PATH; evidence consistency is not cryptographic attestation. Compile probes demonstrate the lock-type requirement, not complete runtime correctness. Retrieval is lexical, opt-in, and currently limited to explicitly C++ or std:: prompts with matching condition-variable or concurrent FIFO terms. Native FIFO status remains unchanged. No generalization or autonomous discovery claim.

## P0-010.7D — v0.10.8

Added developer-reviewed transfer rules for blocking queue readiness predicates and const mutex observers. Four fixed C++20 syntax-only positive/negative probes validate a Boolean truth table and const-locking compilation. Expanded lexical retrieval of the existing condition-variable lock constraint to blocking queues, buffers and mailboxes. Added separate private evidence store and bounded three-store bridge with status reporting. Nine new tests and nine prior technical memory tests passed on Linux GCC 14.2. No model-generated code is compiled or executed. These rules are scoped examples, not proofs of concurrent correctness or autonomous knowledge discovery. Live native inference, transfer quality, and previous outstanding security acceptance remain pending. Latest operator FIFO output applied unique_lock but inverted the wait predicate, attempted to lock a non-mutable mutex in a const member, and could abandon data after closure; no full generated-code verification performed.
Linux Debug CTest 48/48 passed (llama.cpp disabled); Python discovery 108 tests, 107 passed and one platform skip. The final compact guidance wording was additionally checked by the affected three test modules. All four prior pinned source and fixture hashes match. No live Mac or model inference run in this release.

### P0-010.7E — comparative correctness pilot

Added a Python-only matched trial planner, frozen prompts, source hash association, operator review rubric, outcome separation and aggregate computation accounting. Nine new unit tests passed; full Python suite 117 tests, one skipped. C++ unchanged and not rebuilt. Native trial results pending. No generated candidate compilation or execution; independent candidate correctness and cost per verified solution remain unmeasured. Mode B lacks guidance on non-FIFO tasks by design of the existing retrieval store. Source review records are local operator observations, not authenticated evidence.

### P0-010.7F.1 — advisory static constraint screening

Implemented a Python-only, bounded text scanner with line-numbered advisory warnings and source SHA-256. No subprocess, compiler invocation or candidate execution. Five narrow patterns; not a C++ parser, no scope or dataflow analysis. No verified pass inferred from absent warnings. 13 unit tests passed. Full Python discovery: 130 tests, one platform skip (before identifier-only rename SC-005 to SC-011; affected module rerun). C++ unchanged, not rebuilt. Clang AST inspection of arbitrary generated source deferred until compiler isolation is approved; general constraint-driven repair remains pending.

## P0-010.7F.1a
Fixed owner-reported SC-001 false positive against pinned FIFO reference. Added seven regression tests including actual reference, sibling scopes, nested scopes, shadowing and brace initialization. 20 static tests passed; lexical approximation only. Native executable unchanged.

## P0-010.7F.2.03 — Bounded Clang AST Engine

### Environment acceptance

- Dedicated catai-analysis sandbox provisioned.
- Debian 13.8 ARM64.
- Clang 22.1.8.
- C++20 standard library probe passed.
- AST extraction probe passed.
- Preliminary isolation acceptance passed.

### Implementation

- Fixed reviewed source enforcement.
- Bounded compiler output capture.
- Compiler timeout and process resource limits.
- Multiple JSON document parsing.
- AST depth and node limits.
- Declaration identity indexing.
- Reference resolution.
- Qualified type extraction.
- Source location reconstruction.
- Structured analysis reports.

### Validation

- Unit tests: pending local execution.
- Regression tests: pending local execution.
- Live AST extraction: pending.

### Security

- Arbitrary generated-source compilation remains locked.
- Generated executable execution remains disabled.
- Comprehensive isolation acceptance remains outstanding.
- Container image digest pinning remains outstanding.
- Existing security policy unchanged.

