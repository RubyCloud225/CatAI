# Status — 2026-11-27

P0-001: owner validated 5/5 native macOS tests (0.32s). P0-002 implemented; Linux GCC 14.2 build and CTest 7/7 passed. Separate mock HTTP tests passed model listing, inference option mapping and response, unloading and active client cancellation. Real Ollama inference, backend cancellation, macOS build and thermal behavior remain unverified. No active thermal protection or full syntax highlighting yet.

Advanced Eco default: 14B, context 2048, generation cap 1024, threads 2, batch 32, temperature 0.6. Completed requests request unloading. This does not cap GPU power. P0-003 native macOS thermal monitoring next.
