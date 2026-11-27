# CatAI command reference — v0.6.0 (P0-006C)

This root file is the canonical reference for implemented commands. Type `/help` inside CatAI for the short list. Shell commands below are typed into your terminal, not into the model prompt.

## Start CatAI (terminal)

```bash
cd ~/CatAI
bash start.sh
# Optional explicit existing model path:
CATAI_GGUF=/absolute/path/to/model.gguf bash start.sh
```

Starts native interactive DeepSeek-R1 14B with Balanced comfort (10 t/s, 20 s work / 15 s rest). Requires an existing direct-backend build. No automatic downloads, builds, shell tools or gateway startup. Reports are saved relative to the CatAI root. Use `/exit` to stop.

Operator-only preliminary sandbox checks: `bash scripts/openshell_acceptance.sh catai-probe` (after creating and reviewing a disposable local sandbox). See security/README.md; no model permissions are granted.

## Interactive commands (current)

| Command | Purpose |
|---|---|
| `/help` | List interactive commands |
| `/status` | Effective reasoning, comfort and thermal settings |
| `/thermal` | Current OS thermal pressure and settings |
| `/thermal history` | Recorded thermal state changes |
| `/reasoning` | Current reasoning and token limits (GGUF) |
| `/reasoning direct` | 0 reasoning / 2048 answer tokens |
| `/reasoning balanced` | 1024 reasoning / 4096 answer tokens |
| `/reasoning deep` | 2048 reasoning / 4096 answer tokens |
| `/reasoning research` | 4096 reasoning / 8192 answer tokens |
| `/budget` | Show limits |
| `/budget N` | Set total generation budget, 1–12288 |
| `/context` | Show limits |
| `/context N` | Set context, 2048–32768 |
| `/comfort` | Show comfort settings |
| `/comfort cool` | 8 t/s, 15 s work / 20 s rest |
| `/comfort balanced` | Default: 10 t/s, 20 s work / 15 s rest |
| `/comfort performance` | 15 t/s, 45 s work / 5 s rest |
| `/rate N` | Set target, 1–60 t/s (GGUF) |
| `/interval N` | Set work interval, 10–120 seconds |
| `/cooldown N` | Set intermediate rest, 1–60 seconds |
| `/adaptive on` / `/adaptive off` | Toggle adaptive pacing, not emergency protection |
| `/stagnation on` / `/stagnation off` | Toggle token repetition detection |
| `/thinking on` / `/thinking off` | Show/hide reasoning; does not change computation |
| `/color on` / `/color off` | Toggle ANSI colours on supported terminals |
| `/power` | Process CPU time, peak RSS and thermal pressure (not watts) |
| `/report` | Session totals |
| `/report save` | Save report under reports/ |
| `/models` | List backend models |
| `/unload` | Release model |
| `/clear` | Reports no retained conversation context yet |
| `/security` | Show security boundary; locked |
| `/sandbox` | Show same locked security state; no external command execution |
| `/exit` | End session |
| Ctrl+C | Cancel active inference |

Reasoning/comfort/budget/cooling controls require the direct GGUF backend. Changing reasoning mode resets context and budget overrides. Changing comfort resets rate, work/rest and adaptive pacing settings. Model prompts cannot invoke slash commands or tools. The OpenShell probe is operator-only; no model capabilities are unlocked by it.

## P0-006A — OpenShell preparation

Install OpenShell separately using the official instructions: https://docs.nvidia.com/openshell/latest/about/installation . Use a local gateway only; do not connect providers, mount host directories, import credentials or upload proprietary source. See `security/README.md` for the disposable sandbox procedure and acceptance gates.

```bash
openshell --version
openshell sandbox list
openshell sandbox create --help
```

After starting a local gateway per the installed version's instructions, use a new disposable sandbox (see security README):

```bash
openshell sandbox create --name catai-probe --from nvcr.io/nvidia/base/ubuntu:24.04 --policy security/openshell-policy.yaml -- /bin/bash
# From a separate terminal while the sandbox is running:
bash scripts/openshell_probe.sh catai-probe
openshell sandbox delete catai-probe
```

No `/compile`, `/run`, `/read`, `/write` or recursive feedback commands exist yet.

## Historical build and benchmark notes

The sections below preserve previous stage commands for reproducibility; their earlier defaults and pending-feature notes are historical, not current behaviour.


```bash
brew install pkgconf json-c
ollama create cat-ai-advanced-eco -f models/Modelfile.advanced-eco
bash scripts/build.sh
bash scripts/test.sh
bash scripts/run.sh --help
bash scripts/run.sh --status
bash scripts/run.sh --models
bash scripts/run.sh --prompt 'Explain RAII in C++ in five sentences.'
bash scripts/run.sh --profile balanced --prompt 'Explain RAII.'
bash scripts/run.sh --no-color --status
bash scripts/run.sh --unload
```

Run `ollama serve` in a separate terminal if needed. Ctrl+C cancels the client request; verify server-side stop with `ollama ps` and use `ollama stop cat-ai-advanced-eco` if necessary. Completed requests use keep_alive=0. Requests are non-streaming; no chat history yet. To run the optional mock HTTP test, stop Ollama first so port 11434 is free, then run `python3 tests/mock_http_test.py` from the root (after building). Restart Ollama afterwards.

## P0-003 thermal monitoring

```bash
bash scripts/run.sh --thermal
bash scripts/run.sh --status
bash scripts/run.sh --prompt "Explain RAII in C++ in five sentences."
```

Native macOS thermal pressure is sampled every 500 ms during inference. The initial state and changes are printed to the terminal. No sudo is needed. `UNAVAILABLE` is expected on non-macOS systems. P0-004 additionally applies admission and cancellation policy. Ctrl+C remains available for client cancellation.

## P0-004 resource policy

```bash
bash scripts/build.sh
bash scripts/test.sh
bash scripts/run.sh --thermal
bash scripts/run.sh --prompt 'Explain RAII in C++ in five sentences.'
ollama ps
```

Exit 75 indicates thermal cancellation or admission timeout; 130 indicates manual cancellation. Do not deliberately heat the device. Check `ollama ps` following cancellation; stop the model if necessary. The mock HTTP test requires Ollama stopped first.

## P0-004A

```bash
bash scripts/run.sh --profile advanced-cool --prompt "Explain RAII in C++ in five sentences."
# Separate terminal, during generation:
ollama ps
sudo powermetrics --samplers cpu_power,gpu_power -i 1000
```

Stop monitoring with Ctrl+C. Compare with `--profile advanced-eco` after cooling to similar starting conditions. Stop inference if physically uncomfortable. Record power during generation, duration, thermal state and output quality.

## P0-004B hybrid experiments

```bash
bash scripts/run.sh --profile advanced-hybrid --prompt "Explain RAII in C++ in five sentences."
bash scripts/run.sh --profile advanced-hybrid --gpu-layers 8 --prompt "Explain RAII in C++ in five sentences."
```

`--gpu-layers` is accepted only for advanced-hybrid; integer 1–48. This is a requested layer count, not a GPU utilisation percentage. Verify actual allocation using `ollama ps` during generation. Advanced Eco remains default. Advanced Cool remains available.

## P0-004C direct backend (experimental)

```bash
brew install llama.cpp
bash scripts/build.sh -DCATAI_LLAMA=ON -DCMAKE_PREFIX_PATH="$(brew --prefix llama.cpp)"
bash scripts/test.sh
```

If Homebrew does not provide the CMake package, use the upstream llama.cpp source installed with CMake and pass its installation prefix instead. No dependency is downloaded by CatAI itself. The API may change across upstream versions; record `brew list --versions llama.cpp` for reproducibility.

```bash
ollama stop cat-ai-advanced-eco
MODEL="$(ollama show --modelfile deepseek-r1:14b | sed -n 's/^FROM //p' | head -n 1)"
file "$MODEL"
# Confirm it is the existing model blob and begins with GGUF before proceeding.
head -c 4 "$MODEL"; echo
bash scripts/run.sh --profile advanced-eco --gguf "$MODEL" --rate 15 --prompt "Explain RAII in C++ in five sentences."
# Cooler trial, after the machine cools:
bash scripts/run.sh --profile advanced-eco --gguf "$MODEL" --rate 10 --prompt "Explain RAII in C++ in five sentences."
```

The direct backend reads the original weights without modifying them. Stop other loaded Ollama models first (inspect `ollama ps`). Verify Metal offload in the llama.cpp diagnostics, and cancel with Ctrl+C if the machine becomes uncomfortably warm. If the optional build fails, use `bash scripts/build.sh -DCATAI_LLAMA=OFF` and the existing `advanced-cool` profile.


## P0-004C.1 — Terminal presentation

Reasoning is displayed separately by default after inference completes; `--hide-thinking` suppresses it and `--show-thinking` enables it. The direct backend suppresses verbose native diagnostics while retaining warnings/errors. Startup prints backend and target rate before generation. Owner reported direct generation 14.892165 t/s, 791 tokens, 63912 ms total, 10433 ms load; startup header missing. Native presentation fix and sustained thermal performance require owner validation.

## P0-005 interactive terminal

```bash
bash scripts/run.sh --profile advanced-eco --gguf "$MODEL" --rate 15 --interactive
```

Commands: `/help`, `/status`, `/thermal`, `/rate N` (direct backend, 1–60), `/thinking on`, `/thinking off`, `/color on`, `/color off`, `/models`, `/unload`, `/security`, `/exit`. `/clear` reports that prompts currently have no retained conversation context. Direct generation streams text; Ollama remains buffered. Model weights are cached by the direct backend until unload/exit/thermal cancellation. Code highlighting is basic and line-oriented within Markdown fences. Native acceptance pending. Do not enable file or command tools before OpenShell validation.

## P0-005.1 — Adaptive reasoning (direct DeepSeek GGUF)

Balanced is the default for the direct backend. At the interactive prompt:

```text
/reasoning direct
/reasoning balanced
/reasoning deep
/reasoning research
/budget 4096
/context 8192
/status
/report
```

`/budget N` sets the total sampled-token budget, preserving the configured reasoning allowance when possible and assigning the remaining budget to the answer. `/context N` changes context allocation on the next request. Changing reasoning mode resets both overrides. `/thinking off` only changes display. `/report` shows session totals; no file is written. Cancelled/failed requests are counted but partial token metrics are not included. No new model download required.

Mode limits are upper bounds; prompt tokens, thermal restrictions and forced delimiter tokens consume context. Direct mode pre-closes the thinking section; other modes inject a closing delimiter when the effective reasoning allowance is exhausted. This is experimental and needs native inference quality validation. The model may not follow the intended transition. 32K context is opt-in and not memory-validated. Long generations may still warm the machine; use Ctrl+C or lower `/rate` if needed. Mid-inference extended cooling and saved reports are deferred.

### P0-005.2
- `/interval 45` (10–120 seconds): continuous work interval.
- `/cooldown 5` (1–60 seconds): intermediate idle interval; final cooldown unchanged.
- `/adaptive on|off`: enable/disable rate reductions, not emergency cancellation.
- `/stagnation on|off`: enable/disable exact-token repetition heuristic.
- `/thermal history`: sampled state changes per request.
- `/report save`: save aggregate session report in local reports/.
- Balanced: 1024 reasoning, 4096 answer, 5120 total, context 8192.

## P0-005.3 comfort controls (direct GGUF)
- `/comfort balanced` (default): 10 t/s, 20 s work, 15 s rest.
- `/comfort cool`: 8 t/s, 15 s work, 20 s rest.
- `/comfort performance`: 15 t/s, 45 s work, 5 s rest; previously too warm on sustained runs.
- `/comfort`: show effective settings. Manual rate/interval/cooldown/adaptive overrides mark profile custom.
- `/power`: process CPU time, peak RSS and OS thermal state; not watts or energy measurements.
- `/report save`: includes current comfort configuration and lifetime process usage, not historical per-request configuration.
Launch without `--rate` to retain the balanced default. Explicit `--rate` overrides only the rate.

## P0-006C — Operator-only execution broker

| Command | Purpose |
|---|---|
| `/sandbox status` | Display metadata and effective policy of catai-probe; review manually |
| `/sandbox resources` | Inspect guest CPU count, memory, disk and ulimits |
| `/sandbox verify` | Preliminary UID 1000 and writable workspace checks; not isolation certification |
| `/sandbox lock` | Disable diagnostics for remainder of session |
| `/permissions` | Display default-deny model permissions |
| `/audit` | Last 256 timestamped diagnostic events |
| `/audit save` | Create owner-only catai-audit-* file in current directory |

Only exact operator commands dispatch fixed diagnostics. Model output cannot dispatch tools. Requires existing disposable catai-probe on the operator-configured local gateway and OpenShell installed at /opt/homebrew/bin/openshell or /usr/local/bin/openshell. Never use a sandbox containing proprietary data. Diagnostics are synchronous, skipped at serious/critical thermal pressure, followed by at least ten seconds before next inference, with 15-second remote exec timeout, 20-second host deadline and 256 KiB capture ceiling. No host-shell fallback. Any failed diagnostic locks further diagnostics until restart. Host timeout does not independently establish remote termination. No automatic policy attestation, per-process resource enforcement, compilation, or model execution yet.
