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
