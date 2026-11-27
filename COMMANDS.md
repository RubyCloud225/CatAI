# Commands
```bash
bash scripts/build.sh
bash scripts/test.sh
bash scripts/run.sh
bash scripts/run.sh --profile eco
bash scripts/run.sh --profile reasoning
bash scripts/run.sh --profile advanced
bash scripts/run.sh --help
```
Build uses at most two parallel jobs. Tests need no Ollama server. On macOS, install command line tools with `xcode-select --install` if needed. Install CMake separately if unavailable.
