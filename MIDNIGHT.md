# CatAI Midnight — desktop alpha

The C++ Qt Widgets desktop reuses CatAI's SessionState and InferenceSession.
The desktop is optional: the CLI and core have no new Qt dependency.

## macOS Apple Silicon

Install Qt 6 if needed:

    brew install qtbase

Build with both the direct backend and optional desktop:

    bash scripts/build.sh -DCATAI_LLAMA=ON -DCATAI_GUI=ON \
      -DCMAKE_PREFIX_PATH="$(brew --prefix llama.cpp);$(brew --prefix qtbase)"

Preview the native workspace without a model:

    ./build/catai-desktop --preview

Open the live local assistant, using the existing launcher and its local
Ollama model discovery:

    bash start.sh --gui

The existing terminal remains available through bash start.sh.

The running desktop uses the original Nebula cat-face icon in the macOS Dock.
The icon is embedded in the executable, so no external asset or working
directory is required. A distributable .app bundle is not yet provided.

## Desktop alpha

- The desktop opens in an agent-first landing screen. Nebula sits above a
  central prompt; sending opens the conversation, and Open project reveals
  the coding workspace without losing the chat. Chat/Workspace toggles
  between views; Settings contains inference controls and model refresh.
  The landing halo spans Nebula and the illuminated composer.
- Conversation turns display separate user and assistant cards. Model
  reasoning is independently collapsible (collapsed by default); assistant
  Markdown is formatted, with fenced code blocks and a Copy button for each.
  Generated Markdown cannot load external images/files or open links
  automatically. Source code is text only and never executed by the renderer.
- The model picker queries local Ollama tags at startup. Known Qwen2.5-Coder
  instruction tags and DeepSeek-R1 1.5B/14B get an additional native GGUF
  entry when llama.cpp is enabled. The native path uses the appropriate model
  prompt format and paced decoding. Other models use Ollama's own templates.
  Explicit CATAI_GGUF continues to use the existing fixed DeepSeek-format
  launch path. No automatic downloads.
- Comfort is available for all local models, defaults to Cool, and controls
  batch size, thread budget and between-request rest (20/15/5 seconds).
  Cool waits for nominal thermal admission after a FAIR reading. Native
  decoding also pauses for the selected working/rest intervals and emits
  cooling phases to Nebula. Cool also pauses native decoding on FAIR and
  waits for nominal recovery (bounded to two minutes). Ollama cannot pause
  an in-flight request; its
  controls cover admission, request limits, unloading, thermal cancellation
  and rest between requests. The OS thermal state is visible in the GUI.
- Answer length is selectable (2048/4096/8192 requested tokens, default 4096).
  Native DeepSeek gets a separate reasoning allowance, native Qwen goes
  directly to its answer. The existing thermal controller's 512-token hard
  ceiling for non-nominal or unavailable telemetry remains in effect.
  Any model stop/length limit is shown in the transcript. These are ceilings,
  not guaranteed output lengths; model EOS and context limits may also end
  a response.
- Open an operator-selected project and double-click a UTF-8 source file.
- Edit and explicitly save regular text files up to 1 MiB. Files are never
  automatically changed by the assistant.
- Select editor text and add the selection to the prompt explicitly.
- Send prompts, display model reasoning/answer streams and cancel a request.
- Choose comfort and reasoning controls; inspect inference/thermal activity.
- Nebula, the original blue-grey procedural 3D cat, uses a continuous tapered
  spline tail, green eyes and articulated facial features. It follows the
  cursor in its habitat, blinks, wanders and curls up after 25 seconds.
  Click it or resume typing to wake it with a stretch and yawn.
- Build runs the selected trusted project's already-configured CMake build
  (project/build/CMakeCache.txt), with operator confirmation and no shell.
  Output is displayed in diagnostics; a normal zero exit makes Nebula jump,
  while failure causes an ear droop. Inference cannot start during a build.
- Its dependency-free C++ mesh renderer uses depth-buffered triangles and
  lighting. Idle animation pauses when hidden, while inference or a build
  is active, during cooling (sleeping pose), and once the cat is asleep.

The desktop uses the same native resource policy. It serialises inference,
does not provide model-directed file access, and does not expose arbitrary
shell, patch approval, model-directed compilation, verification or strategy-learning
controls. Those operator-controlled workflows stay in the CLI for now.
User-initiated file editing is a native workspace operation, not a sandbox.
Generated text is unverified and never executed automatically.

## Focused smoke test

    bash tests/test_start.sh
    ctest --test-dir build -R 'P0-011|P0-007B1_command_dispatch' --output-on-failure

Then launch the preview and live desktop on the target Mac; verify open/save
on a disposable project, send a prompt, observe cooling, and cancel a second
request. Full Qt/macOS/Metal acceptance is pending.
