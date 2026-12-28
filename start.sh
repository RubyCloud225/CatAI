#!/usr/bin/env bash
# Operator launcher: optional read-only calendar snapshot and local Ollama discovery.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CALENDAR_PYTHON="$HOME/.catai-calendar-venv/bin/python"
if [[ $# -eq 2 && $1 == --calendar-setup ]]; then
    if [[ ! -x "$CALENDAR_PYTHON" ]]; then
        echo 'Create the calendar venv and install dependencies first (see COMMANDS.md).' >&2
        exit 1
    fi
    exec "$CALENDAR_PYTHON" "$ROOT/scripts/calendar_bridge.py" setup "$2"
elif [[ $# -eq 1 && $1 == --calendar-disable ]]; then
    exec "$CALENDAR_PYTHON" "$ROOT/scripts/calendar_bridge.py" disable
fi
APP="$ROOT/build/catai"
GUI=false
if [[ $# -eq 1 && $1 == --gui ]]; then
    APP="$ROOT/build/catai-desktop"
    GUI=true
elif [[ $# -ne 0 ]]; then
    echo 'Usage: bash start.sh [--gui] (optional CATAI_GGUF=/absolute/model/path)' >&2
    exit 2
fi
if [[ ! -x "$APP" ]]; then
    echo "CatAI executable is not built: $APP. See COMMANDS.md for native build commands." >&2
    exit 1
fi

# Only opted-in users have a consent record. No login, provisioning or network
# request is attempted for other users. A failed refresh never stops CatAI.
export CATAI_CALENDAR_STARTUP=unavailable
if [[ -e "$HOME/.catai-calendar/credentials.json" ]]; then
    if [[ -x "$CALENDAR_PYTHON" ]]; then
        if "$CALENDAR_PYTHON" "$ROOT/scripts/calendar_bridge.py" refresh; then
            export CATAI_CALENDAR_STARTUP=ready
        else
            echo 'Calendar unavailable; continuing with local tasks.' >&2
        fi
    else
        echo 'Calendar venv unavailable; continuing with local tasks.' >&2
    fi
fi

SERVER_PID=''
SERVER_LOG=''
cleanup() {
    # Only terminate a server launched by this shell. Never stop an existing server.
    if [[ -n "$SERVER_PID" ]]; then
        if kill -0 "$SERVER_PID" 2>/dev/null; then
            kill "$SERVER_PID" 2>/dev/null || true
            for _ in {1..10}; do
                kill -0 "$SERVER_PID" 2>/dev/null || break
                sleep 0.1
            done
            if kill -0 "$SERVER_PID" 2>/dev/null; then
                kill -KILL "$SERVER_PID" 2>/dev/null || true
            fi
        fi
        wait "$SERVER_PID" 2>/dev/null || true
    fi
}
trap cleanup EXIT

ollama_ready() {
    curl --noproxy '*' --silent --fail --connect-timeout 1 --max-time 1         --output /dev/null http://127.0.0.1:11434/api/tags
}

MODEL="${CATAI_GGUF:-}"
if [[ -z "$MODEL" ]]; then
    command -v ollama >/dev/null || { echo 'Ollama not found. Set CATAI_GGUF to an existing GGUF file.' >&2; exit 1; }
    command -v curl >/dev/null || { echo 'curl is required for local Ollama readiness checks.' >&2; exit 1; }

    # Match the native CatAI client's loopback endpoint, not a remote OLLAMA_HOST.
    export OLLAMA_HOST=127.0.0.1:11434
    if ! ollama_ready; then
        SERVER_LOG="$(mktemp "${TMPDIR:-/tmp}/catai-ollama.XXXXXX")"
        echo "Starting local Ollama server (log: $SERVER_LOG)"
        ollama serve >"$SERVER_LOG" 2>&1 &
        SERVER_PID=$!
        ready=false
        for _ in {1..20}; do
            if ollama_ready; then ready=true; break; fi
            if ! kill -0 "$SERVER_PID" 2>/dev/null; then break; fi
            sleep 1
        done
        if [[ "$ready" != true ]]; then
            echo "Ollama did not become ready. See $SERVER_LOG or set CATAI_GGUF." >&2
            exit 1
        fi
    else
        echo 'Local Ollama server already running.'
    fi

    # The GUI discovers installed models itself; avoid requiring DeepSeek.
    if [[ "$GUI" == true ]]; then
        cd "$ROOT"
        if [[ -z "$SERVER_PID" ]]; then
            exec "$APP" --profile advanced-eco --interactive
        fi
        "$APP" --profile advanced-eco --interactive
        exit $?
    fi

    MODFILE="$(ollama show --modelfile deepseek-r1:14b)" || { echo 'Cannot locate local DeepSeek-R1 14B. Check Ollama or set CATAI_GGUF.' >&2; exit 1; }
    MODEL="$(printf '%s\n' "$MODFILE" | sed -n 's/^FROM //p' | sed -n '1p')"
    # Ollama may quote paths containing spaces.
    if [[ "$MODEL" == \"*\" ]]; then MODEL="${MODEL:1:${#MODEL}-2}"; fi
fi

if [[ "$MODEL" != /* || ! -f "$MODEL" || ! -r "$MODEL" ]]; then
    echo 'Model must be a readable local file with an absolute path. Set CATAI_GGUF explicitly.' >&2
    exit 1
fi

cd "$ROOT"
if [[ -z "$SERVER_PID" ]]; then
    # No child server to manage: preserve the original exec-based launcher.
    exec "$APP" --profile advanced-eco --gguf "$MODEL" --interactive
fi
# Keep the owner shell alive until CatAI exits so the EXIT trap can reap Ollama.
"$APP" --profile advanced-eco --gguf "$MODEL" --interactive
