#!/usr/bin/env bash
set -euo pipefail
out=$(printf '/repair benchmark\n/repair run\n/repair\n/repair status\n/repair reset\n/repair cancel\n/report\n/exit\n' | "$1" --interactive --no-color 2>&1)
grep -q 'No eligible correction' <<< "$out"
grep -q 'Repair attempts: 0 / 2 | eligible: no' <<< "$out"
grep -q 'Repair session cleared' <<< "$out"
grep -q 'requests: 0' <<< "$out"

grep -q 'No eligible correction chain' <<< "$out"

grep -q "Benchmark requires the direct local GGUF backend" <<< "$out"
