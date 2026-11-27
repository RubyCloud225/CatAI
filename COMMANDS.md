# Commands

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

Native macOS thermal pressure is sampled every 500 ms during inference. The initial state and changes are printed to the terminal. No sudo is needed. `UNAVAILABLE` is expected on non-macOS systems. This is observation only, not thermal enforcement. Ctrl+C remains available for client cancellation.
