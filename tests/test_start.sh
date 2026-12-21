#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
mkdir -p "$D/project/build" "$D/bin" "$D/tmp"
cp "$ROOT/start.sh" "$D/project/start.sh"
touch "$D/model space.gguf"

cat > "$D/project/build/catai" <<'MOCK'
#!/usr/bin/env bash
if [[ "${0##*/}" == catai-desktop && "$TEST_MODE" != explicit ]]; then
    [[ $# == 3 && $1 == --profile && $2 == advanced-eco && $3 == --interactive ]] || exit 9
else
    [[ $# == 5 && $1 == --profile && $2 == advanced-eco && $3 == --gguf && $4 == "$TEST_MODEL" && $5 == --interactive ]] || exit 9
fi
[[ $PWD == "$TEST_ROOT" ]] || exit 8
echo "${0##*/}" >> "$TEST_EVENTS"
if [[ "$TEST_MODE" == cold ]]; then
    [[ -f "$TEST_READY" ]] || exit 7
fi
exit "${TEST_EXIT:-0}"
MOCK
cat > "$D/bin/curl" <<'MOCK'
#!/usr/bin/env bash
[[ "${*: -1}" == http://127.0.0.1:11434/api/tags ]] || exit 9
echo probe >> "$TEST_EVENTS"
[[ "$TEST_MODE" == warm || -f "$TEST_READY" ]]
MOCK
cat > "$D/bin/ollama" <<'MOCK'
#!/usr/bin/env bash
[[ "$OLLAMA_HOST" == 127.0.0.1:11434 ]] || exit 9
case "$*" in
    'serve')
        echo serve >> "$TEST_EVENTS"
        if [[ "$TEST_MODE" == failed ]]; then exit 4; fi
        trap 'rm -f "$TEST_READY"; echo stopped >> "$TEST_EVENTS"; exit 0' TERM
        touch "$TEST_READY"
        while true; do sleep 0.1; done
        ;;
    'show --modelfile deepseek-r1:14b')
        echo show >> "$TEST_EVENTS"
        if [[ "$TEST_MODE" == missing_model ]]; then exit 5; fi
        printf 'FROM "%s"\n' "$TEST_MODEL"
        ;;
    *) exit 9 ;;
esac
MOCK
chmod +x "$D/project/build/catai" "$D/bin/ollama" "$D/bin/curl"
cp "$D/project/build/catai" "$D/project/build/catai-desktop"
export TEST_MODEL="$D/model space.gguf" TEST_ROOT="$D/project" PATH="$D/bin:$PATH"
export TEST_EVENTS="$D/events" TEST_READY="$D/ready" TMPDIR="$D/tmp"
export OLLAMA_HOST=example.invalid:9999

: > "$TEST_EVENTS"
TEST_MODE=explicit CATAI_GGUF="$TEST_MODEL" bash "$D/project/start.sh"
[[ "$(cat "$TEST_EVENTS")" == catai ]]

: > "$TEST_EVENTS"
TEST_MODE=explicit CATAI_GGUF="$TEST_MODEL" bash "$D/project/start.sh" --gui
[[ "$(cat "$TEST_EVENTS")" == catai-desktop ]]

: > "$TEST_EVENTS"
TEST_MODE=warm CATAI_GGUF= bash "$D/project/start.sh"
[[ "$(cat "$TEST_EVENTS")" == $'probe\nshow\ncatai' ]]

: > "$TEST_EVENTS"
TEST_MODE=warm CATAI_GGUF= bash "$D/project/start.sh" --gui
[[ "$(cat "$TEST_EVENTS")" == $'probe\ncatai-desktop' ]]

: > "$TEST_EVENTS"
TEST_MODE=cold CATAI_GGUF= bash "$D/project/start.sh" --gui
[[ "$(grep -c '^serve$' "$TEST_EVENTS")" == 1 ]]
[[ "$(grep -c '^stopped$' "$TEST_EVENTS")" == 1 && ! -e "$TEST_READY" ]]
grep -qx catai-desktop "$TEST_EVENTS"
if grep -qx show "$TEST_EVENTS"; then exit 1; fi

: > "$TEST_EVENTS"
TEST_MODE=cold CATAI_GGUF= bash "$D/project/start.sh"
[[ "$(grep -c '^serve$' "$TEST_EVENTS")" == 1 ]]
[[ "$(grep -c '^stopped$' "$TEST_EVENTS")" == 1 && ! -e "$TEST_READY" ]]
grep -qx catai "$TEST_EVENTS"

# Nonzero CatAI exit must be preserved and the owned server reaped.
: > "$TEST_EVENTS"
rc=0
TEST_MODE=cold TEST_EXIT=6 CATAI_GGUF= bash "$D/project/start.sh" || rc=$?
[[ "$rc" == 6 && ! -e "$TEST_READY" ]]
grep -qx stopped "$TEST_EVENTS"

: > "$TEST_EVENTS"
if TEST_MODE=failed CATAI_GGUF= bash "$D/project/start.sh"; then exit 1; fi
grep -qx serve "$TEST_EVENTS"
if grep -qx catai "$TEST_EVENTS"; then exit 1; fi

: > "$TEST_EVENTS"
if TEST_MODE=missing_model CATAI_GGUF= bash "$D/project/start.sh"; then exit 1; fi
if grep -qx catai "$TEST_EVENTS"; then exit 1; fi

if TEST_MODE=explicit CATAI_GGUF="$D/missing" bash "$D/project/start.sh"; then exit 1; fi
if bash "$D/project/start.sh" --rate; then exit 1; fi
rm "$D/project/build/catai"
if bash "$D/project/start.sh"; then exit 1; fi
echo 'PASS launcher explicit path, warm server, cold startup, cleanup, failure and quoting'
