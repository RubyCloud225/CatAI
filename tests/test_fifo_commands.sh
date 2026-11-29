#!/usr/bin/env bash
set -euo pipefail
out=$(printf '/repair behavior\n/repair status\n/repair cancel\n/repair run\n/report\n/exit\n' | "$1" --interactive --no-color 2>&1)
grep -q 'Behavioural repair requires direct local GGUF' <<< "$out"
grep -q 'Repair session cleared' <<< "$out"
grep -q 'No eligible correction chain' <<< "$out"
grep -q 'requests: 0' <<< "$out"
