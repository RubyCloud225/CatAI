#!/usr/bin/env bash
# Operator launcher: no downloads, builds, sandbox provisioning or eval.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ $# -ne 0 ]]; then echo 'Usage: bash start.sh (optional CATAI_GGUF=/absolute/model/path)' >&2; exit 2; fi
if [[ ! -x "$ROOT/build/catai" ]]; then echo 'CatAI is not built. See COMMANDS.md for the native build command.' >&2; exit 1; fi
MODEL="${CATAI_GGUF:-}"
if [[ -z "$MODEL" ]]; then
    command -v ollama >/dev/null || { echo 'Ollama not found. Set CATAI_GGUF to an existing GGUF file.' >&2; exit 1; }
    MODFILE="$(ollama show --modelfile deepseek-r1:14b)" || { echo 'Cannot locate local DeepSeek-R1 14B. Check Ollama or set CATAI_GGUF.' >&2; exit 1; }
    MODEL="$(printf '%s\n' "$MODFILE" | sed -n 's/^FROM //p' | sed -n '1p')"
    # Ollama may quote paths containing spaces.
    if [[ "$MODEL" == \"*\" ]]; then MODEL="${MODEL:1:${#MODEL}-2}"; fi
fi
if [[ "$MODEL" != /* || ! -f "$MODEL" || ! -r "$MODEL" ]]; then echo 'Model must be a readable local file with an absolute path. Set CATAI_GGUF explicitly.' >&2; exit 1; fi
cd "$ROOT"
exec "$ROOT/build/catai" --profile advanced-eco --gguf "$MODEL" --interactive
