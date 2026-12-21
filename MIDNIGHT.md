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

## Desktop alpha

- Open an operator-selected project and double-click a UTF-8 source file.
- Edit and explicitly save regular text files up to 1 MiB. Files are never
  automatically changed by the assistant.
- Select editor text and add the selection to the prompt explicitly.
- Send prompts, display model reasoning/answer streams and cancel a request.
- Choose comfort and reasoning controls; inspect inference/thermal activity.
- The original procedural 3D cat walks in its Midnight habitat and curls up
  after 25 seconds without editing or prompt activity. Click it to wake it.
- Its dependency-free C++ mesh renderer uses depth-buffered triangles and
  lighting. Idle animation pauses when hidden, while inference is active,
  during cooling (sleeping pose), and once the cat is asleep.

The desktop uses the same native resource policy. It serialises inference,
does not provide model-directed file access, and does not expose arbitrary
shell, patch approval, compilation, verification or strategy-learning
controls. Those operator-controlled workflows stay in the CLI for now.
User-initiated file editing is a native workspace operation, not a sandbox.
Generated text is unverified and never executed automatically.

## Focused smoke test

    bash tests/test_start.sh
    ctest --test-dir build -R 'P0-011|P0-007B1_command_dispatch' --output-on-failure

Then launch the preview and live desktop on the target Mac; verify open/save
on a disposable project, send a prompt, observe cooling, and cancel a second
request. Full Qt/macOS/Metal acceptance is pending.
