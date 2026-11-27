#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
mkdir -p "$D/project/build" "$D/bin"
cp "$ROOT/start.sh" "$D/project/start.sh"
touch "$D/model space.gguf"
cat > "$D/project/build/catai" <<'MOCK'
#!/usr/bin/env bash
[[ $# == 5 && $1 == --profile && $2 == advanced-eco && $3 == --gguf && $4 == "$TEST_MODEL" && $5 == --interactive ]] || exit 9
[[ $PWD == "$TEST_ROOT" ]] || exit 8
MOCK
cat > "$D/bin/ollama" <<'MOCK'
#!/usr/bin/env bash
[[ "$*" == 'show --modelfile deepseek-r1:14b' ]] || exit 9
printf 'FROM "%s"\n' "$TEST_MODEL"
MOCK
chmod +x "$D/project/build/catai" "$D/bin/ollama"
export TEST_MODEL="$D/model space.gguf" TEST_ROOT="$D/project" PATH="$D/bin:$PATH"
CATAI_GGUF="$TEST_MODEL" bash "$D/project/start.sh"
CATAI_GGUF= bash "$D/project/start.sh"
if CATAI_GGUF="$D/missing" bash "$D/project/start.sh"; then exit 1; fi
if bash "$D/project/start.sh" --rate; then exit 1; fi
rm "$D/project/build/catai"
if bash "$D/project/start.sh"; then exit 1; fi
echo 'PASS launcher explicit path, discovery, quoting, invalid input and missing binary'
