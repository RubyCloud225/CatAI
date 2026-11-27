# CatAI

**Local AI for software development, with computational pacing and thermal-aware resource management.**

CatAI is a lightweight C++20 terminal assistant designed to make capable local language models practical on everyday development machines. Rather than maximising inference throughput, it aims to preserve model capability while controlling computational demand, thermal pressure and interference with other workloads.

**Development status:** v0.5.0 (P0-005) · Experimental · macOS Apple Silicon is the primary target.

## Features

- Local inference through Ollama or an optional direct llama.cpp backend.
- Controlled token-generation pacing with synchronised decode operations in the direct backend.
- Native macOS thermal pressure monitoring and reactive admission/cancellation policy.
- Configurable CPU threads, context, token budgets and supported GPU offloading options.
- CPU-only fallback, experimental hybrid execution and preventative cooldowns.
- Coloured terminal diagnostics, separately displayed model-generated reasoning and performance statistics.
- Cancellable single-request inference without a paid inference API.

Interactive text sessions, live direct-backend reasoning and answer streaming, basic fenced-code highlighting and direct-model reuse are implemented in source. Native acceptance is pending. Ollama replies remain buffered; prompts are independent until conversation history is implemented. Repository tools and sandboxed execution remain planned.

## Why CatAI?

Smaller models may reduce resource demand but can also struggle with demanding software-engineering tasks. CatAI explores a different approach: retain a capable model and deliberately pace its execution. This makes throughput a configurable trade-off rather than the sole optimisation objective.

### Preliminary results

Owner-reported experiments on an Apple M4 Pro with 24 GB unified memory, using DeepSeek-R1 14B and the same short RAII prompt:

| Configuration | Generated tokens/s | Physical warmth (subjective) |
|---|---:|---|
| Ollama, automatic GPU allocation | 26.46 | Warm |
| Ollama, 16 GPU layers requested | 8.48 | Warm |
| Ollama, CPU-only requested | 6.12 | Noticeably cooler |
| Direct llama.cpp, 15 t/s target | 14.89 | Cold / comfortable |

All monitored runs reported NOMINAL thermal pressure. These are preliminary single-prompt observations, not controlled energy benchmarks. Token counts and load times varied; actual Ollama allocation and active power consumption were not independently verified. No guaranteed temperature, power cap or energy-saving percentage is claimed.

## Getting started

### Requirements

- macOS with Apple Silicon (primary tested platform).
- C++20 compiler, CMake, libcurl, pkg-config and json-c.
- Ollama and a local model for the Ollama backend.
- llama.cpp and a compatible DeepSeek-R1 14B GGUF for direct inference.

The portable Linux build supports Ollama, but native thermal readings are unavailable there. Python 3 is optional for mock HTTP tests, not required by the application.

### Build

From the repository root:

```bash
brew install cmake pkgconf json-c llama.cpp
bash scripts/build.sh -DCATAI_LLAMA=ON \
    -DCMAKE_PREFIX_PATH="$(brew --prefix llama.cpp)"
bash scripts/test.sh
```

For an Ollama-only build, use `bash scripts/build.sh -DCATAI_LLAMA=OFF`. The llama.cpp API can change; record the installed version when reporting build issues.

### Recommended: paced local inference

If using an existing Ollama installation, obtain the model if needed:

```bash
ollama pull deepseek-r1:14b
```

With Ollama running, identify the existing GGUF blob. Check that its first four bytes are `GGUF` before using it. Stop other loaded models to avoid competing for resources.

```bash
MODEL="$(ollama show --modelfile deepseek-r1:14b | sed -n 's/^FROM //p' | head -n 1)"
file "$MODEL"
head -c 4 "$MODEL"; echo
ollama stop cat-ai-advanced-eco
bash scripts/run.sh --profile advanced-eco --gguf "$MODEL" \
    --rate 15 --prompt "Explain RAII in C++ in five sentences."
```

If the model alias is not loaded, the stop command may be unnecessary. You can alternatively set `MODEL` to an explicitly selected compatible local GGUF path. The direct backend does not require a running Ollama server once the model path is known. The current direct prompt format is specific to DeepSeek-R1 distilled models.

Use `--rate 10` for a more conservative pacing target, `--hide-thinking` to hide generated reasoning, or `--no-color` for plain output. The reasoning toggle changes presentation, not the reasoning compute budget. Ctrl+C requests cancellation.

### Interactive terminal (P0-005)

```bash
bash scripts/run.sh --profile advanced-eco --gguf "$MODEL" --rate 15 --interactive
```

Type a prompt and press Enter. `/help` lists local commands, `/thinking off` hides generated reasoning, `/rate 10` changes direct pacing, `/unload` releases cached model weights, `/security` displays the current restrictions, and `/exit` closes the session. Ctrl+C requests cancellation. Direct model weights are reused between prompts, but each prompt gets a fresh context. Basic fenced-code highlighting supports common C/C++/Rust/Python tokens; it is not a full parser. Model text is sanitised before rendering. No model-directed commands are dispatched. The native process remains unsandboxed. Thermal monitoring runs during inference; cooldowns persist within the session, not across unrelated processes. Idle memory pressure management and multi-turn context remain future work.

### Ollama fallback

```bash
# Start ollama serve in another terminal if needed.
ollama create cat-ai-advanced-eco -f models/Modelfile.advanced-eco
bash scripts/run.sh --status
bash scripts/run.sh --profile advanced-cool --prompt "Explain RAII."
```

The CLI defaults to the Ollama Advanced Eco profile unless a direct GGUF is selected. Advanced Cool requests CPU-only execution; verify allocation with `ollama ps` during inference.

See [COMMANDS.md](COMMANDS.md) for additional commands.

## Architecture

```text
Terminal interface
        |
Resource controller <--- Native thermal monitor
        |
Inference backend interface
        |--------------------------|
   Ollama client             llama.cpp backend
                                   |
                           Computational pacer
                                   |
                              CPU / Metal
```

The resource controller restricts newly admitted requests, requests cancellation under serious or critical thermal pressure, and applies recovery/cooldown rules. Direct inference pacing synchronises decoding before waiting, rather than delaying the display of generated text. Cancellation is cooperative; an in-progress GPU operation may not stop immediately. Ollama server-side termination is best effort and must be verified separately. Cooldowns are process-local and do not coordinate unrelated processes. Thermal pressure is not a direct temperature measurement.

## Security and privacy

**Current boundary:** CatAI is a native user-permission process, not a sandbox. It performs local inference and displays text. It does not provide model-directed file access, shell execution, repository modification or autonomous tools. The Ollama client targets the loopback endpoint; direct inference reads the selected model file. Local inference is not equivalent to operating-system isolation.

Do not give generated code execution authority merely because it came from a local model. Review it before running it. Avoid entering secrets into prompts unnecessarily.

### Planned capability isolation

Native inference and thermal controls remain separate from future model-directed tools. OpenShell is planned as an enforced sandbox for development tools, subject to compatibility and security validation. It is not installed or integrated by this release.

| Capability | Proposed default |
|---|---|
| Approved project input | Explicitly selected, read-only |
| Sandbox scratch workspace | Read/write |
| Host shell, personal files, credentials and unrelated repositories | Denied |
| External network | Denied |
| File changes outside the sandbox | Explicit user approval through a trusted boundary |
| Future document, network or agent tools | Separate capability-specific isolation |

Design requirements: least privilege, default deny, no model-controlled permission escalation, revocation, audit logging and fail-closed enforcement. Do not mount the entire home directory or expose host credentials. Validate traversal and symlink handling, denied access, network restrictions and sandbox failure before enabling tools. No future capability inherits permissions merely because another capability was approved.

## Roadmap

| Stage | Scope | State |
|---|---|---|
| P0-001 | Project initialisation | Native tests passed |
| P0-002 | Ollama API | Native tests and live inference passed |
| P0-003 | Thermal monitoring | Native live observation passed |
| P0-004 | Reactive resource policy | Native regression suite passed |
| P0-004A/B | CPU-only and hybrid experiments | Live observations recorded |
| P0-004C/C.1 | Direct pacing, startup header and reasoning display | Live Mac inference and presentation validated |
| P0-005 | Interactive terminal, live direct reasoning/answer streams and basic code colours | Linux core tests passed; native direct build pending |
| P0-005.1 | Adaptive reasoning and token budgets | Linux core validated; native direct backend pending |
| P0-006 | OpenShell and capability-based permission boundaries | Planned |
| P0-007 | Conversation history | Planned |
| P0-008 | Approved repository/file awareness | Planned; gated on sandbox validation |
| P0-009 | Sustained thermal, quality and energy benchmarks | Planned |

The latest reported Linux suite contains 23 regression tests and eight mock HTTP checks; the latest explicitly reported native CTest suite contains 10 tests. Sustained thermal benchmarking, native regression rerun and end-to-end thermal-triggered cancellation remain open. See [STATUS.md](STATUS.md) for implementation records.

## Contributing and licence

CatAI is currently a private development project with potential for an open-source release. A licence has not yet been selected; this README does not grant redistribution rights. An MIT licence for original application code is under consideration. Third-party libraries and model weights retain their own licences; review their terms separately before redistribution. Model weights are not bundled with CatAI.

Keep changes small, run regression tests, and document hardware, model version, configuration and measured results when making performance claims. CatAI is independent of MAHQ and does not contain its proprietary algorithms.

## Adaptive reasoning (P0-005.1)

The direct DeepSeek GGUF backend defaults to Balanced; all modes retain the same 14B model and configured pacing.

| Mode | Reasoning cap | Answer cap | Context |
|---|---:|---:|---:|
| Direct | 0 | 2048 | 4096 |
| Balanced | 512 | 4096 | 8192 |
| Deep | 2048 | 4096 | 16384 |
| Research | 4096 | 8192 | 32768 |

Use `/reasoning balanced`, `/budget 4096`, `/context 8192`, `/status` and `/report`. Mode changes reset manual overrides. The limits count sampled tokens, not injected delimiter tokens; all tokens consume context. Counts are attributed by phase at token boundaries. The thermal controller may lower the effective budget. The experimental forced transition changes the model context and may affect quality; native validation is outstanding. Higher context sizes require memory testing. The report is session-local, not a power measurement. See COMMANDS.md for details.

## P0-005.2 adaptive control
Direct GGUF inference pauses at synchronized decode boundaries after 45 seconds of work for 5 seconds, retaining its context. After two pauses the target is capped at 12 t/s; non-nominal pressure caps it at 8 t/s. Serious/critical cancellation remains active. Timing is not a hard deadline for an individual decode or model load. Balanced now allows 1024 reasoning + 4096 answer tokens. Exact repeated token windows can trigger the existing closing-delimiter injection after at least 256 reasoning tokens; semantic paraphrases may evade detection and false positives are possible. This is not a quality guarantee. `/status` shows configuration; `/report save` writes aggregate metrics and sampled thermal transitions to reports/ in the working directory, without prompt text. Cooling totals exclude failed/cancelled requests; total throughput includes pauses during generation. No measured power or temperature is inferred from thermal pressure.

## v0.5.3
Direct GGUF defaults to balanced thermal comfort (10 t/s, 20 s work, 15 s rest), independent of reasoning mode. `/comfort` switches profiles; `/power` exposes unprivileged process resource counters, not actual hardware power. Emergency thermal safeguards remain in place. For real power measurements, a user may independently run macOS powermetrics in another terminal. No model-controlled execution or file access is added.

## v0.6.0 — P0-006A

Default-deny capability state, `/security` and `/sandbox` locked diagnostics, operator-only OpenShell smoke probe and restrictive policy template. See [COMMANDS.md](COMMANDS.md) for the full current command reference and [security/README.md](security/README.md) for setup and acceptance gates. Native inference is unchanged and is not sandboxed. No model-controlled file or execution tools are enabled.

## P0-006B — launcher and preliminary acceptance tooling
- `bash start.sh` launches the existing native direct backend with Balanced defaults, using local Ollama model metadata or `CATAI_GGUF` (absolute readable path). No builds, downloads or gateway startup.
- `bash scripts/openshell_acceptance.sh catai-probe` extends the operator smoke probe with symlink/traversal write-denial checks. These may be denied by Unix permissions alone and are not proof of isolation. All capabilities remain locked; live Mac gateway, effective policy, readable canary, controlled network tests, host isolation, resource limits and failure-closed tests are outstanding.

## P0-006C — Operator diagnostic broker
Use `bash start.sh`, then `/sandbox status`, `/sandbox resources`, `/sandbox verify`, `/permissions`, `/audit`, `/audit save`. Review policy manually before diagnostics. Only the fixed disposable `catai-probe` is targeted. `/sandbox lock` disables further diagnostics until restart. Model-generated commands are never dispatched. See COMMANDS.md for exact restrictions and outstanding acceptance requirements. No compiler or repository access is enabled.
