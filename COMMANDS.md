# CatAI command reference — v0.10.4 (P0-010.5)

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
| `/clear` | Clears retained conversation context |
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

Commands: `/help`, `/status`, `/thermal`, `/rate N` (direct backend, 1–60), `/thinking on`, `/thinking off`, `/color on`, `/color off`, `/models`, `/unload`, `/security`, `/exit`. `/clear` clears retained conversation context (P0-007A). Direct generation streams text; Ollama remains buffered. Model weights are cached by the direct backend until unload/exit/thermal cancellation. Code highlighting is basic and line-oriented within Markdown fences. Native acceptance pending. Do not enable file or command tools before OpenShell validation.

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

## P0-007A — Compact conversation memory

| Command | Behaviour |
|---|---|
| `/memory` | Show enabled state, retained turns, payload bytes and eviction count |
| `/memory on` | Enable retention of completed turns (default) |
| `/memory off` | Disable retention and clear existing history |
| `/memory clear` | Clear history without changing enabled state |
| `/history` | Display retained excerpts, not a full transcript |
| `/session new` | Clear conversation context; does not reset security, thermal settings or audit counters |
| `/clear` | Alias for `/memory clear` |

In RAM, maximum 8 turns and 8192 payload bytes, user excerpt 1024 bytes and answer excerpt 2048 bytes per turn. No raw thinking is retained. Only completed responses are retained. Prompt augmentation is limited to 4096 bytes and further reduced using a conservative byte-based allowance from the effective context and generation budget. Old turns are omitted first; the current prompt is unchanged. Excerpts are lossy head/tail clipping with omission markers and angle brackets escaped by substitution; this can change code. No extra model calls, semantic summarization or KV-cache compression. Explicit session persistence is described below. Security permissions unchanged.

## P0-007B — Explicit compressed session persistence

| Command | Behaviour |
|---|---|
| `/session save NAME` | Save current retained excerpts to `sessions/NAME.catz`; refuses overwrite |
| `/session load NAME` | Replace current in-memory conversation with saved excerpts after validation |
| `/session new` | Clear current in-memory conversation only; saved files remain |

Names: 1–48 ASCII letters, digits, underscores or hyphens. Memory must be enabled. No automatic saves or loads; no raw reasoning, permissions, settings or audit history stored. zlib compression is lossless over the already-lossy excerpts, not encryption. Owner-only directory/files, bounded compressed input and decompression, symlink rejection and strict format checks. Saved files are ignored by Git. To remove a saved session, exit CatAI and use the terminal (e.g. `rm sessions/demo.catz`). Clearing memory does not delete saved files. Do not save sensitive content unless you accept local plaintext-equivalent storage. Requires zlib >= 1.2.9 (CMake checks dependency).

### P0-007B.1 — Input handling
Use `/paste`, enter multiple lines, then enter `/end` on its own line to submit one prompt. `/cancel` discards the paste. Maximum paste payload: 32 KiB; actual inference context limits still apply. Commands outside paste mode accept surrounding spaces, tabs and CRLF. Enter each operator command separately after `You >` appears. Startup banner: `CatAI 0.7.1 | P0-007B.1`. Session save/load remains local, explicit, and never delegated to the model. Native acceptance pending.

## P0-007B.2 — Output provenance

Model response header: blue, explicitly unverified. Reasoning: grey. Local session save/load/clear and report/audit save confirmations: green `[CatAI: SUCCESS]`; local errors: red `[CatAI: ERROR]`. Inference completion: purple, not a verified action. `/color off` retains text labels. Code syntax colours remain unchanged. These labels distinguish application events from model claims; they are not a security boundary.

## P0-008A — Operator-selected repository excerpts

- `/repo open .` — open current Git working tree (explicit operator action).
- `/repo` — display selected root.
- `/repo read include/catai/Comfort.hpp` — read and select first 1536 bytes of one permitted source file; inspect before prompting.
- `/repo context` — display selected excerpt.
- `/repo clear` — remove excerpt and active memory.
- `/repo close` — close root and clear active memory.

Only explicit commands read native host files. No model filesystem tools, automatic indexing, Git execution, writes or OpenShell repository transfer. Selected excerpts may be included in subsequent prompts when the conservative byte allowance permits. Use local GGUF only for sensitive content; this interface is not a confidentiality boundary. Session saving is blocked while a repository is open. Previously saved sessions are not erased by closing a repository.

## P0-008B — Bounded repository discovery (0.8.1)

| Command | Behaviour |
|---|---|
| `/repo index` | Explicitly rebuild permitted source-path index; reports partial results if scan limits reached |
| `/repo tree` | Display up to 100 indexed relative paths (flat tree) |
| `/repo find Comfort` | Case-sensitive literal substring search of indexed relative paths; up to 20 results |
| `/repo search apply_comfort` | Case-sensitive literal text search (not semantic or AST symbol lookup); reports path and line, up to 20 results |
| `/repo status` | Read `.git/HEAD` only; branch ref or detached HEAD; working-tree changes not inspected |
| `/repo read include/catai/Comfort.hpp 2 8` | Select inclusive one-based line range; max 1536 source bytes, first 64 KiB scanned |
| `/repo read PATH` | Add first 1536 bytes of permitted source file |
| `/repo context` | Display retained excerpts, newest additions last |
| `/repo context clear` | Clear selected excerpts and active conversation memory; keep index and repository open |
| `/repo close` | Close repository and clear index, excerpts and active memory |

Run `/repo index` again after changes; stale indexed paths are revalidated before reading. Max 4096 paths, 512 KiB path payload (excludes allocation overhead), 16384 directory entries and approximately 2 seconds per scan/search (checked between filesystem operations, not a hard I/O deadline). Search reads at most 64 KiB per file and 4 MiB total; results can be partial. No symlink traversal or hard-linked files. Original source allowlist retained. Up to four excerpts, with a shared 4096-byte limit including labels; oldest evicted first. Only newest whole excerpts fitting the existing conservative context allowance are injected, and only with direct GGUF. No raw repo-derived conversation retained while repository open. No native Git subprocess, no working-tree diff/status, no automatic model file tools or OpenShell import. Operator-only native reads are not sandbox enforcement.

## P0-008C.1 — Sandbox source transport probe (0.8.2)

`/repo sandbox probe` closes any active repository, clears active conversation memory, and requests a fixed synthetic header from the existing disposable `catai-probe` OpenShell sandbox. The fixed remote operation creates a private temporary directory under `/sandbox`, writes a synthetic header, reads it, and removes the temporary files on normal exit. The broker requires the exact expected output and locks diagnostics on failure. Output is limited to 2 KiB, with a 15-second remote timeout and 20-second local deadline. Source context is labelled untrusted and follows the existing context allowance. The command does not run inference. `/repo context` shows the excerpt; `/repo close` clears it. Session saving is blocked while this context is active. `/audit` records the operation. No host repository is copied or mounted. No arbitrary remote path, model-directed access, or compilation is enabled. Live sandbox execution and cleanup after interruption require macOS acceptance; this is a transport probe, not complete sandbox repository support.

## P0-008C.2 — Operator-only sandbox source import (terminal)

Exit CatAI before importing. Inspect `openshell status` and `openshell sandbox get catai-dev` and confirm the local authenticated gateway and restricted disposable sandbox. Review the source files, then run:

```bash
python3 scripts/openshell_import.py include/catai/Comfort.hpp include/catai/Profile.hpp
```

Type `IMPORT` to approve the exact staged bytes and hashes. Only these two CatAI headers are supported, 64 KiB each, no symlinks/hardlinks, no repository mount. Each run creates a fresh private `/sandbox/catai-import-...` directory, preserving the include paths, uploads the selected files and verifies remote SHA-256. The directory path is printed; no automatic deletion or model access. A failed import may leave partial data; inspect/delete the disposable sandbox manually when finished. No session capabilities are unlocked. Python 3 standard library only; no additional AI calls. This is a terminal helper, not a slash command. Offline checks: `python3 tests/test_import.py`.

## P0-009A.1 — Operator-reviewed structured patches (terminal)

```bash
python3 tests/test_patch.py
python3 scripts/make_patch_example.py > /tmp/catai-patch.json
python3 scripts/openshell_patch.py SNAPSHOT /tmp/catai-patch.json
python3 scripts/openshell_patch.py SNAPSHOT /tmp/catai-patch.json --apply
```

Use a previously checksum-verified import containing both Comfort.hpp and Profile.hpp. The JSON schema requires exactly `target`, `original_sha256`, `original`, `replacement`, `explanation`. Original and replacement are complete file texts. Review mode is read-only; apply mode requires typing `PATCH` and creates a fresh candidate snapshot, not an in-place change. Both original remote and native source are preserved. Model explanations are unverified. No compilation or automatic model dispatch. `/patch` commands are not implemented yet.

## P0-009A.2 — Interactive patch workflow (CatAI 0.9.0)

Run `bash start.sh` from the CatAI checkout (native direct GGUF backend). Use only the disposable `catai-dev` sandbox, after reviewing the authenticated gateway and restrictive effective policy. Import both approved CatAI headers first if a checksum-verified snapshot is unavailable.

| Command | Effect |
|---|---|
| `/patch snapshot /sandbox/catai-import-<24 lowercase hex digits>` | Select an existing isolated snapshot; no reads or verification yet; discards previous pending proposal. |
| `/patch propose include/catai/Comfort.hpp` | Prompt for a one-line change description (1–512 bytes), retrieve exact source from OpenShell, and make one local inference request. `include/catai/Profile.hpp` is the only other accepted target. |
| `/patch` | Display snapshot, pending and reviewed flags, and unverified model JSON. |
| `/patch validate` | Validate strict JSON, exact original bytes, replacement and both remote source files; display deterministic diff and bind review to both file hashes. No writes. |
| `/patch diff` | Display the last reviewed diff without inference. |
| `/patch apply` | Redisplay diff, require exact `PATCH` approval on a separate line, recheck the snapshot and create a new checksum-verified candidate. No native writes or compilation. |
| `/patch reject` | Discard pending proposal without changing the selected snapshot. |

Model response must be a bare JSON object with string fields `replacement` (complete updated source) and `explanation`. No Markdown fences. Original SHA-256 is calculated independently by Python, not supplied by the model. The model does not receive conversation history or other repository excerpts for this operation. Invalid bridge responses or failures lock diagnostics until CatAI restarts; restart does not grant model tools. Pending proposal lives in memory only and is cleared on apply, explicit rejection, snapshot change, repository switch/clear/close, session new/clear, or sandbox lock. `/audit` and `/audit save` record the bridge operation outcome but not raw source content. Review the actual diff, not the model's explanation. A checksum-verified candidate is not a compiled or tested candidate.

Limits: two allowlisted headers, target at most 2 KiB for interactive proposals, model output at most 16 KiB, request 128 KiB, helper output 256 KiB, helper wall-clock deadline 180 s, underlying OpenShell commands bounded as before. No new model, no native repository modification, no arbitrary shell commands. Existing 10 t/s, 20 s work / 15 s rest defaults are unchanged. Helper failures can leave partial remote data; remote cleanup and cancellation are unverified. Python 3 is required at a standard system/Homebrew location. The build embeds the trusted checkout path for the helper; rebuild if the checkout moves.

Tests: `bash scripts/test.sh`; `python3 tests/test_interactive_patch.py`; `python3 tests/test_patch.py`; `python3 tests/test_import.py`. Optional mock HTTP suite: `python3 tests/mock_http_test.py build/catai` (requires port 11434 free; do not run against an active Ollama server).

## P0-009B.1 — Operator-only compile-time verification

Exit CatAI before running this command to avoid concurrent inference and compilation:

```bash
python3 scripts/openshell_compile.py /sandbox/catai-import-<24-hex-character-id>
```

Use the actual candidate path printed by `/patch apply`. Review `openshell status` and `openshell sandbox get catai-dev` first, then approve with `COMPILE`. The script checks both source hashes, stages private copies and invokes a fixed C++20 syntax-only harness inside OpenShell. No generated executable is run. A missing compiler is a blocker, not a pass. No host compiler fallback. The existing interactive commands are unchanged.

Offline regression: `python3 tests/test_compile.py`.

### Development sandbox routing (P0-009B.1-dev)

Source import, patch bridge and compiler use fixed `catai-dev`. Existing `/sandbox` and `/repo sandbox probe` diagnostics still target `catai-probe` only; they do not attest the development sandbox. Run `bash scripts/openshell_acceptance.sh catai-dev` and review effective policy before any transfer. Re-import both headers; old probe snapshot paths are not portable. No runtime execution or host fallback.

## P0-009B.2 — Fixed runtime regression fixtures

Close CatAI inference. Review authenticated gateway and restrictive `catai-dev` policy. Use the original pinned two-header import (not a model candidate). Run each command separately and approve each with `TEST`:

```bash
SNAPSHOT=/sandbox/catai-import-8d7e15454f199fc85c71e28e
python3 scripts/openshell_regression.py "$SNAPSHOT" --case baseline
python3 scripts/openshell_regression.py "$SNAPSHOT" --case compile-error
python3 scripts/openshell_regression.py "$SNAPSHOT" --case behavior-error
python3 scripts/openshell_regression.py "$SNAPSHOT" --case timeout
python3 tests/test_regression.py
```

Baseline tests B01 presets, B02 application, B03 lookup and B04 unrelated fields. Compile-error appends a fixed preprocessor error in a disposable staging copy; behavior-error changes cooling assignment in a disposable staging copy; timeout runs a fixed sleep under a one-second timeout. Success means the expected outcome was observed, including expected failures for negative fixtures. Both original source hashes are rechecked after every completed remote invocation. Source hashes are pinned to the reviewed original; arbitrary model-generated programs remain prohibited. Hard limit values are printed and checked; this does not establish actual enforcement of every resource ceiling or lost-gateway cancellation. No host execution fallback, no new interactive commands, no C++ rebuild. If OpenShell maps guest nonzero statuses to a generic status, negative fixtures fail closed and require transport investigation.

### P0-009B.2 macOS offline test correction

`python3 tests/test_regression.py` selects Linux guest-shell fixtures on Linux and native fixed-fixture Clang smoke tests on macOS (one platform test is skipped). Native smoke tests use subprocess deadlines, not Linux resource ceilings, and do not certify sandbox enforcement. The production OpenShell script and its mandatory hard limits are unchanged. Run all four live OpenShell cases separately.

## P0-009B.3 — Interactive verification
Select `/patch snapshot PATH` first (successful `/patch apply` also selects the new candidate). Review the displayed hashes and the authenticated gateway / restrictive catai-dev policy before typing `VERIFY`. All commands are operator-only.

| Interactive command | Action |
|---|---|
| `/compile` | Syntax and fixed compile-time checks only |
| `/test` | Run pinned baseline regression only; refuses modified sources |
| `/verify` | Compile, then run baseline tests if hashes are pinned; otherwise report compiled-runtime-locked |
| `/verify status` | Show historical outcome and snapshot path; not current attestation |
| `/diagnostics` | Display up to 4096 bytes of retained untrusted diagnostics |
| `/diagnostics clear` | Clear diagnostic text |

The direct model unloads before verification; no inference occurs during the synchronous bridge. Serious/critical thermal states defer launch, and a ten-second recovery gate follows bridge operations. No automatic correction, no native compiler fallback and no arbitrary candidate runtime execution. Existing offline macOS regression hotfix included.

```bash
python3 tests/test_interactive_verify.py
python3 tests/test_regression.py
```

## P0-009C.1 — Operator-stepped diagnostic correction

Build with `bash scripts/build.sh -DCATAI_LLAMA=ON -DCMAKE_PREFIX_PATH="$(brew --prefix llama.cpp)"` and run `bash scripts/test.sh`. Offline Python: `python3 -m unittest discover -s tests -p 'test_*.py'`.

| Command | Purpose |
|---|---|
| `/repair` | Generate one correction from the last eligible compile failure in the active patch lineage |
| `/repair run` | Run bounded correction chain from eligible compiler failure; requires PATCH and VERIFY approvals for every candidate |
| `/repair status` | Show attempts used (maximum two) and eligibility |
| `/repair reset` | Clear correction lineage and pending proposal |
| `/repair cancel` | Same as reset; no automatic execution is scheduled |

Select an imported two-header snapshot, `/patch propose include/catai/Comfort.hpp`, describe a legitimate change, `/patch validate`, `/patch diff`, `/patch apply` (approve `PATCH`), then `/compile` (approve `VERIFY`). If compilation fails with a recognised source diagnostic, `/repair status` should show eligibility. `/repair` consumes one attempt and retrieves the failed source only if both verified hashes still match. Validate, review, approve and compile the correction using the existing commands. A successful compilation ends eligibility. No correction is generated for unverified outcomes. A repeat of the same previously attempted source hashes is refused. New explicit patch tasks start a new budget; reset/cancel clears the task rather than granting more attempts on the existing failure. `/diagnostics clear` invalidates retained repair evidence. Manual /repair does not schedule upload or compilation; /repair run orchestrates these operations with explicit approval at each stage. Runtime remains pinned to the original approved fixture. Native source is untouched. The model must return valid JSON; a rejected or cancelled attempt still consumes its budget. Compiler diagnostic classification is conservative and heuristic, not a security proof. Live Mac/Metal and actual correction acceptance remain outstanding.

### Malformed model proposal (P0-009C.1 hotfix)
Invalid JSON or proposal schema during `/patch validate` is a recoverable rejection, not a broker lock. Use `/patch` to inspect, `/patch reject` to discard, then `/patch propose PATH` to retry. Enter commands individually. Actual bridge failures and apply failures still lock diagnostics; restart only after investigating. Compiler repair requires real source diagnostics.

### P0-009C.2 — Bounded repair orchestration
After an approved candidate fails compilation, run `/repair status` and then `/repair run` if eligible. The controller generates a correction, validates it, displays the diff, requests `PATCH`, then requests `VERIFY` for compilation. A further eligible compile failure schedules the second and final repair. A rejected proposal, cancelled approval, infrastructure failure, repeated source or exhausted budget stops the chain. No runtime test is scheduled. `/repair` still generates one correction manually. `Ctrl+C` or declining approval stops further queued stages; remote cancellation is not certified.

### P0-009C.4 — Grammar-constrained amendments (0.9.4)

No new interactive commands. `/patch propose`, `/repair`, and `/repair run` use the direct GGUF structured generation path automatically. Normal chat and reasoning are unrestricted. The final answer must follow the two-field JSON grammar; non-whitespace text sharing the natural reasoning delimiter causes rejection. Incomplete generation is not captured. Existing schema, checksums, review and approval still apply. No unconstrained fallback is permitted for structured generation.

```bash
bash scripts/build.sh -DCATAI_LLAMA=ON -DCMAKE_PREFIX_PATH="$(brew --prefix llama.cpp)" && bash scripts/test.sh
python3 -m unittest discover -s tests -p 'test_*.py'
bash start.sh
```

Publication (operator-owned local Git history): inspect `git status --short`, `git diff`, `git log --all --oneline`, `git log --all --name-only --format=` and review all historical content for private source, credentials, model weights and personal data before staging or pushing. `.gitignore` does not remove tracked content or historical secrets. Do not publish until native grammar acceptance and licence choice are reviewed.

### P0-009C.5 — Repair integrity and failed-attempt feedback (0.9.5)

No new commands. `/repair status` additionally shows the historical failed-source hashes when available. `/repair` prints the exact target source SHA-256 retrieved from OpenShell after the verification fingerprint is checked. `/patch validate` continues to show original/replacement hashes for valid edits and now reports both even when they are identical (`No change`). No-change and invalid model JSON are recoverable proposal rejections; neither permits upload.

If a correction is rejected by `/patch validate`, inspect `/patch`, then use `/patch reject`. If the failed snapshot is unchanged and an attempt remains, `/repair run` may be used again with the same original task and compiler diagnostics. A new attempt is still charged for every correction inference started. The source fingerprint is rechecked before preparing, validating and applying. Repeatedly validating or discarding a rejected proposal never restores the attempt budget. At 2/2, stop; `/repair reset` clears the lineage and does not restore eligibility for an old failed candidate. New development tasks start a separate session. Gateway or source-binding failures still lock the broker.

The prompt prioritises the first located compiler error (heuristic), includes bounded diagnostics and one previous failed input excerpt/rejection, and requests a different local strategy when needed. The full repair history is in memory only; no model-controlled execution, runtime permission changes or native writes. Grammar enforcement and thermal settings are unchanged. Existing pinned source files remain unchanged.

A correction that recreates an exact previously failed two-file hash combination is rejected during validation, before upload. This detects byte-identical regressions, not semantically equivalent solutions.

`/diagnostics clear` also clears the retained repair lineage and prior excerpts. A fresh task is required to start a new correction session.

### P0-009C.6 — Controlled fault-injection benchmark

`/repair benchmark` prepares a deterministic, intentionally broken `total_duration` amendment against the original two checksum-pinned headers. Requires a fresh selected baseline snapshot and direct GGUF backend. No inference or upload occurs during preparation. The exact fixture is `inline constexpr int total_duration(const Comfort& c) { return c.work + c.resst; }` (nonexistent member). The source token binds both baseline hashes; the original snapshot remains unchanged. Use `/patch`, `/patch validate`, `/patch diff`, `/patch apply` (approve `PATCH`), `/compile` (approve `VERIFY`), `/repair status`, `/repair run`. Review each correction and approve `PATCH` and `VERIFY` separately. Stop at two attempts. Runtime execution remains locked. While benchmark lineage is active, `/compile` (or `/verify`, compile-only) uses a fixed independent harness that also checks `total_duration` for all three presets and a synthetic profile. Deleting the function or returning the wrong values fails compilation. Inspect the final diff for preservation of unrelated code; these checks are not full behavioural verification. Use `/verify status`, `/repair status`, `/diagnostics`, `/report` and `/power` to record results. No native source modification or automatic model permissions.

### P0-010.1 — Advisory task classification

- `/classify` displays the last admitted inference request assessment (or `none`).
- `/classify TEXT` previews a classification of standalone text without inference, repository context, or changing the last assessment.
- An automatic `[task]` line precedes inference. Structured patch and repair classification uses trusted command state and the original task, not the generated JSON or injected diagnostic text.
- Suggested reasoning tokens (256/512/1024) are advisory only, not effective token limits. `/reasoning`, `/budget`, `/context` and all thermal controls retain existing behaviour. Ollama budgets remain backend-managed. No new permissions or persistence.

Examples: `/classify What is FIFO?`, `/classify Write a C++ class`, `/classify Write a thread-safe FIFO queue`.

### P0-010.2 — Adaptive reasoning (direct GGUF only)

- `/adaptive reasoning on` — opt in to per-request caps for simple conversation and source explanation.
- `/adaptive reasoning off` — restore the selected profile.
- `/adaptive reasoning status` — display mode and last allocation (ceilings, not consumed tokens).
- Explicit `/reasoning MODE` or `/budget N` disables adaptive reasoning. Context, thermal pacing and coding/patch/repair budgets remain unchanged.

### P0-010.3 — Advisory reasoning progress (direct GGUF)

`/stagnation on` enables the existing exact-token detector and the new advisory lexical detector. `/stagnation off` disables both. The new detector does not force a transition or change budgets. After inference, `[progress]` reports completed 40-word windows, peak adjacent-word-pair overlap against the previous four windows, and alerts (two consecutive windows with at least 60% overlap). `/report` includes session lexical alerts. Only reasoning text is examined; no raw text is persisted by this detector. Short reasoning may produce no complete windows. ASCII lexical overlap is not semantic equivalence or a measure of correctness.

## P0-010.4 — Adaptive context selection

- `/adaptive context on` — opt in to ranking existing operator-selected repository excerpts for ordinary direct GGUF inference.
- `/adaptive context off` — restore existing recency-based selection (default).
- `/adaptive context status` — show mode, without inference.
- `/context preview TEXT` — show ranked excerpts under a 4096-byte ceiling, without inference; actual request allowance may be smaller.

Ranking uses case-insensitive ASCII identifier matches, weighting source labels 4 and source text 1, with newest first for ties. Exact duplicate excerpts are removed. Whole excerpts are selected under the existing byte allowance (maximum 4096); unmatched excerpts can still be included if room permits. This is not semantic retrieval or a tokenizer-based budget. Patch/repair prompts and security policy are unchanged. No new files are read automatically.

## Independent FIFO benchmark (P0-010.5)

Terminal only; close CatAI inference before running. Review `benchmarks/fifo/queue.hpp` and `check.cpp`. Only checksum-pinned fixed fixtures execute, never model candidates.

```bash
python3 tests/test_fifo_benchmark.py
python3 scripts/fifo_benchmark.py --local --case baseline
python3 scripts/fifo_benchmark.py --case baseline
python3 scripts/fifo_benchmark.py --case compile-error
python3 scripts/fifo_benchmark.py --case behavior-error
```

Remote commands require reviewed restrictive `catai-dev` policy, authenticated gateway and explicit `FIFO` approval. Local mode is offline fixture testing, not security acceptance. Negative case success means the expected defect was detected. No arbitrary source paths accepted.

## P0-010.6A — Restricted behavioural correction

Run `python3 scripts/fifo_repair.py` after checking the authenticated OpenShell gateway and restrictive catai-dev policy. Approve the fixed failing fixture with `FIFO`. Copy the displayed multiline prompt into CatAI using `/paste` and `/end` in another terminal. Close CatAI before continuing. Paste only the one-line model replacement statement. Approve the pinned reference verification with `VERIFY`. At most two proposals; previously failed or non-identical unreviewed sources are rejected without compilation. Only fixed reviewed fixtures execute. `--local` runs fixed offline fixtures and is not sandbox acceptance. `python3 tests/test_fifo_repair.py` runs seven offline tests. This is operator-mediated, not native automatic repair.

## P0-010.6B — Native pinned FIFO repair

With direct GGUF and authenticated OpenShell catai-dev, review the restrictive policy, then enter `/repair behavior`, approve `FIFO`, inspect evidence, and enter `/repair run`. The grammar-constrained model proposes a single statement in JSON; an exact pinned-reference match is required before `VERIFY` approval. Rejected proposals consume an attempt; use `/repair run` once more if eligible. `/repair status` and `/verify status` display historical state; `/repair cancel` clears it. Arbitrary generated source is never executed. The two-attempt cap applies per session. No new sandbox permissions.

## P0-010.7A — Persistent verified strategy memory (operator-mediated)

With CatAI inference closed, review the authenticated OpenShell gateway and restrictive catai-dev policy. Run `python3 scripts/strategy_memory.py learn` and approve with `LEARN`. Both checksum-pinned FIFO fixtures run again; only expected independent outcomes permit storage. No model text is executed. `python3 scripts/strategy_memory.py status` displays the stored evidence. `python3 scripts/strategy_memory.py retrieve 'Write a thread-safe FIFO queue with graceful shutdown'` prints scoped, developer-reviewed advice if applicable. Paste that advice with the task into CatAI using `/paste` and `/end`. Retrieval is not automatic yet. Default store: `~/.catai/strategies.json` (private directory/file); `--store PATH` before the subcommand selects a different location. To remove the default record, run `rm ~/.catai/strategies.json`. No source or conversation text is retained.

## P0-010.7B — Native persistent strategy memory (v0.10.6)

- `/strategy on`: enable relevant reviewed FIFO advice retrieval for ordinary local GGUF coding requests, for this session only.
- `/strategy off`: disable retrieval (default at startup).
- `/strategy status`: show retrieval mode and whether the reviewed strategy is stored.
- `/strategy learn`: after `/repair behavior` and successful `/repair run` (approve FIFO and VERIFY), type LEARN to retain the verified evidence pair. No additional fixture execution or model inference is performed for retention.
- Existing `python3 scripts/strategy_memory.py learn|status|retrieve` commands remain available.

The store remains `~/.catai/strategies.json`. Retrieval uses only the current user prompt, not repository excerpts or model output, and never augments patch or repair prompts. It is bounded by a conservative byte allowance. If the local bridge fails, retrieval is disabled and normal inference continues without guidance. This feature does not permit model-generated code execution. To test automatic retrieval, restart CatAI, enable `/strategy on`, then ask the original concurrent FIFO coding question without manually appending advice. Look for `[strategy] Reviewed FIFO guidance included`. A new implementation is not automatically verified by retrieval.

## P0-010.7C — Verified technical constraints (v0.10.7)

Close CatAI inference. Run `python3 scripts/technical_memory.py learn` and type `LEARN` to compile two fixed, developer-reviewed C++20 syntax-only probes locally. No generated source or executable is run. `python3 scripts/technical_memory.py status` displays evidence; `python3 scripts/technical_memory.py retrieve 'Write C++ condition variable code'` previews advice. Default store `~/.catai/constraints.json` is separate from existing FIFO evidence; `--store PATH` before the subcommand selects an alternative. Existing `/strategy on` retrieves both applicable records for ordinary local coding tasks, within the existing 1024-byte guidance ceiling and context allowance. Look for `[strategy] Reviewed programming guidance included`. `/strategy status` and `/strategy learn` continue to describe and retain FIFO evidence only. Technical learning is explicit via the Python CLI. `python3 tests/test_technical_memory.py` runs nine regression tests. No arbitrary source execution, no new sandbox permissions.

## P0-010.7D — Concurrency knowledge transfer (v0.10.8)

With CatAI closed, run `python3 scripts/generalization_memory.py learn` and approve with `LEARN`. Four fixed local C++20 syntax-only probes validate the blocking queue readiness truth table and const observer mutex rule. No executable or model source runs. `python3 scripts/generalization_memory.py status` reports evidence; `python3 scripts/generalization_memory.py retrieve 'Implement a C++20 blocking mailbox'` previews scoped advice. `python3 scripts/technical_memory.py retrieve 'Implement a C++20 blocking mailbox'` previews the existing lock rule if learned. The new private store is `~/.catai/concurrency.json`; existing memory files are unchanged. `/strategy status` now reports all three stores; `/strategy on` retrieves matching complete guidance in technical-first order within 1024 bytes. `/strategy learn` remains restricted to FIFO repair evidence. Matchers are lexical and assume a blocking queue with close-or-data semantics, not a generic concurrency proof. Use `python3 tests/test_generalization_memory.py` for nine regression tests. No additional runtime execution permissions.

## P0-010.7E — Comparative correctness pilot (operator source review)

No candidate is compiled or executed by this script. C++ version remains 0.10.8.
The three existing knowledge stores must be populated using their existing `learn` commands.

```bash
python3 tests/test_compare_correctness.py
python3 scripts/compare_correctness.py plan --repeats 1
python3 scripts/compare_correctness.py list
python3 scripts/compare_correctness.py prompt 01-fifo-A
python3 scripts/compare_correctness.py template 01-fifo-A > ~/fifo-A-review.json
python3 scripts/compare_correctness.py record 01-fifo-A ~/fifo-A.cpp ~/fifo-A-review.json
python3 scripts/compare_correctness.py summary
```

The plan freezes exact prompt text and reviewed advice with hashes. It rotates A/B/C order across tasks and repeats. A is unassisted, B is the existing FIFO strategy alone (no matching guidance for mailbox/buffer, hence an additional unassisted control), C is the existing combined retrieval. Read `guidance` bytes in `list` to see actual exposure. Use fresh CatAI sessions, `/strategy off`, `/memory off`, `/adaptive reasoning off`, `/reasoning balanced`, `/comfort balanced`, and keep the same model, context, sampling configuration and cooling settings. Use `/paste` and `/end` for the printed prompt, capture final inference statistics, and save only candidate C++ code separately. Do not execute generated code. Edit the review template with actual metrics and pass/fail/unknown for every criterion. Unknown is not a pass. If the candidate contains a clear defect mark fail; if a criterion is not applicable, mark unknown and document why separately. Source review is not compiler or behavioural verification. Keep generated source and records outside the public repository. Only candidate hashes, not candidate text, are retained by this script. Use a distinct `--dir` before the subcommand for a new experiment. Existing plan/results are not overwritten. Local records are not tamper-proof.

See `benchmarks/COMPARATIVE_REVIEW.md` for the review rubric.

## P0-010.7F.1 — Advisory static constraint analysis

With CatAI closed, save only candidate C++ source (no Markdown fences) outside the repository, for example `~/fifo-C.cpp`. Run:

```bash
python3 tests/test_static_constraints.py
python3 scripts/static_constraints.py ~/fifo-C.cpp
```

The tool reads at most 64 KiB and prints JSON with source SHA-256 and line-numbered warnings. It does not compile, execute, modify, or upload source. It checks recognizable lexical patterns for SC-001 (lock type), SC-002 (positive empty predicate), SC-003 (const mutex), SC-009 (closure-only guard), SC-011 (exception pointer comparison). Warnings require human review; absence of warnings is not a pass. Macro/preprocessor conditional, raw string, line-splice and fenced inputs are unsupported. No automatic inference or repair integration. Clang AST, scope/dataflow analysis and the remaining constraints are deferred pending a safe compiler isolation path.

## P0-010.7F.1a — Scope hotfix
SC-001 now tracks supported lock declarations within active brace scopes, including shadowing. Run `python3 tests/test_static_constraints.py` (20 tests) and `python3 scripts/static_constraints.py benchmarks/fifo/queue.hpp` (empty findings; review-required). No compiler or executable invocation.

## Clang AST Analysis — P0-010.7F.2.03

Run bounded AST unit tests:

    python3 tests/test_clang_ast.py

Analyse the reviewed semantic fixture:

    python3 scripts/clang_ast.py

Display the complete parsed AST:

    python3 scripts/clang_ast.py --raw

Analysis requires operator approval and uses catai-analysis.

Arbitrary generated-source compilation and execution remain locked.
Successful AST extraction does not establish behavioural correctness.


## P0-012A — Local task agent

Desktop: choose **Tasks** in the top bar to add, edit, prioritise and change task status. **Prepare chat plan** fills an empty composer with a planning prompt for review; press Send explicitly to use the selected local model. It never sends automatically.

Terminal (inside CatAI):

```text
/todo add high 2027-03-01 Research Review benchmark evidence
/todo add normal - Learning Practise Mandarin
/todo list
/todo edit 2 normal 2027-03-05 Learning Practise Mandarin
/todo status 1 doing
/todo status 1 done
/todo list all
/todo plan
/todo ask
```

Priority: `high`, `normal`, `low`. Dates: `YYYY-MM-DD` or `-`; category is a single token in the CLI. Status: `open`, `doing`, `blocked`, `done`. `/todo plan` ranks the next three actionable tasks and lists blockers without inference. `/todo ask` explicitly submits a bounded review-only brief to the selected local inference backend; it cannot modify tasks or execute tools. Such prompts may appear in retained conversation memory if enabled. No external accounts, background scheduling, credential storage, notifications, or tool permissions are added.

Tasks persist outside the repository in `~/.catai-todo/tasks.tsv`, with an owner-only directory and file. This is local plaintext storage, not encryption. Do not store passwords, secrets or sensitive personal details. Completed tasks remain in history, and the initial store is limited to 512 records. No personal tasks are bundled.

Targeted portable test: `c++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude tests/test_todo_agent.cpp -o /tmp/catai-todo-test && /tmp/catai-todo-test`. CTest target: `P0-012A_todo_agent`. Native Qt desktop build and runtime acceptance are separate.

## P0-012B — Natural-language task chat

Select **Task chat** next to the desktop composer, then talk normally:
- "Add a high-priority task to review the proposal next Tuesday."
- "Move the meeting to Friday, and mark the report done."
- "What should I work on today?"

Switch off Task chat to return to regular coding chat. In the terminal use
`/todo chat on`, plain-language messages, and `/todo chat off`, or use
`/todo tell TEXT` for a single request. Task chat uses the selected inference backend
and the existing context/memory pipeline; the task snapshot and generated proposal
may be retained in conversation history. Use a trusted local model and avoid secrets.

The model can propose up to 12 adds, edits or status changes per response.
Relative dates use the machine's local date. Ordinary planning answers are
read-only. A strict, bounded response protocol is checked before a review
shows the exact before/after values; only **Apply task changes** (desktop)
or typing `APPLY` (terminal) saves them. The operator can reject the whole batch.
The store compares the reviewed snapshot under its lock and rejects stale
reviews, malformed rows, unknown IDs, unsupported commands and incomplete
generation. It never deletes tasks or grants model tool access.

Task-chat prompts are limited to 4096 request bytes and a 10000-byte task
snapshot; larger task lists can still be managed manually. Model reliability
varies: malformed or non-protocol answers cannot mutate the store. The
feature does not send messages, create calendar events or schedule reminders;
a requested reminder is a dated task only.

Portable acceptance tests: `P0-012A_todo_agent` and
`P0-012B_todo_conversation` (CTest). Native Qt and live inference acceptance
remain separate.

## P0-012C — Daily briefing and read-only Google Calendar

CatAI now shows overdue and due-today actionable tasks, blocked tasks and the next
three priorities at startup. Desktop: **Briefing** (opens automatically when
tasks exist or today's calendar is refreshed). Terminal: `/todo brief`.
**Prepare chat plan** puts the briefing in the composer for explicit sending;
`/todo brief ask` explicitly sends it to the selected model. Use a trusted
local model; a submitted briefing may appear in retained chat history. Task chat
also includes the authorised same-day calendar snapshot (up to 6000 bytes) for
scheduling advice; regular coding chat does not automatically include it.
Scheduling, invitation sending and calendar writes are not supported.

### One-time setup (only on your Mac)

1. In Google Cloud Console, enable Google Calendar API, configure the OAuth
   consent screen, add your account as a test user if needed, and create an
   OAuth client of type Desktop app. Keep the downloaded client JSON outside
   this checkout. CatAI requests only `calendar.events.owned.readonly`.
2. Use an authenticated **local** OpenShell gateway. Do not attach credentials,
   providers, host mounts or proprietary code to this dedicated sandbox. Review
   `security/openshell-calendar-policy.yaml` and your installed OpenShell CLI.
   Create a separate sandbox with a reviewed image containing /usr/bin/curl:

   ```bash
   openshell sandbox create --name catai-calendar \
       --from nvcr.io/nvidia/base/ubuntu:24.04 \
       --policy security/openshell-calendar-policy.yaml \
       --detach -- /bin/sleep infinity
   openshell sandbox get catai-calendar --policy-only
   openshell policy list catai-calendar
   openshell sandbox exec -n catai-calendar --no-tty -- /usr/bin/curl --version
   ```

   Verify the effective policy/revision really applies, no providers or mounts
   are attached and the sandbox is local. Do not change catai-dev or catai-analysis.
   If supported, test denial of a disallowed network endpoint and a non-GET
   request using no credentials; never use real tokens for policy probes.
   An older OpenShell release may lack the required flags or REST enforcement;
   upgrade rather than weakening the policy. The bridge rejects unexpected
   effective policy fields and differences, including expanded defaults;
   investigate the displayed policy before adapting to your installed release.
3. From the CatAI checkout, install the optional OAuth and policy dependencies:

   ```bash
   python3 -m venv "$HOME/.catai-calendar-venv"
   "$HOME/.catai-calendar-venv/bin/python" -m pip install google-auth-oauthlib PyYAML
   bash start.sh --calendar-setup "$HOME/Downloads/client_secret_….json"
   ```

   Substitute the actual downloaded filename. Complete Google consent in your
   browser. No password is entered into CatAI. The host helper exchanges the
   code and refreshes the token with Google; only a short-lived access token
   passes via stdin through the local OpenShell gateway to curl. The refresh
   token is stored in a private local JSON file (not encrypted); keep the
   machine and OAuth client configuration trusted. Google consent scope covers
   owned calendars, but the sandbox request is restricted to the primary calendar.

4. Rebuild the updated application with your existing native build settings.
   Start using `bash start.sh` or `bash start.sh --gui`. The launcher refreshes
   today's primary calendar once per launch when consent exists; an unavailable
   calendar does not prevent startup. The snapshot is a private file outside
   the checkout, limited to event title and start/end (no attendees, notes or
   locations), capped at 100 events, and rejected on a stale date or refresh
   failure. No polling or background notification service.

Disable with `bash start.sh --calendar-disable`; also revoke the OAuth grant
in your Google Account and delete the dedicated sandbox if no longer needed.
No other sandbox's network permissions are changed. Native Mac/OpenShell/Google
live acceptance is required; offline fixtures do not certify actual enforcement.

Offline tests: `P0-012C_todo_briefing` (CTest), plus
`python3 tests/test_calendar_bridge.py` with PyYAML installed.
