#!/usr/bin/env bash
set -euo pipefail
p=$(mktemp -d); trap 'rm -rf "$p"' EXIT
mkdir "$p/.git" "$p/src"
printf 'ref: refs/heads/main\n' > "$p/.git/HEAD"
printf 'one\napply_comfort\nthree\n' > "$p/src/a.cpp"
out=$(printf '/repo open %s\n/repo index\n/repo tree\n/repo find a.cpp\n/repo search apply_comfort\n/repo status\n/repo read src/a.cpp 2 2\n/repo context\n/repo context clear\n/repo close\n/report\n/exit\n' "$p" | "$1" --interactive --no-color 2>&1)
printf '%s\n' "$out"
grep -Fq 'Indexed 1 files' <<< "$out"
grep -Fq 'src/a.cpp:2: apply_comfort' <<< "$out"
grep -Fq 'Git HEAD: ref: refs/heads/main' <<< "$out"
grep -Fq 'src/a.cpp lines 2-2' <<< "$out"
grep -Fq 'requests: 0' <<< "$out"
! grep -Fq '[CatAI: ERROR]' <<< "$out"
