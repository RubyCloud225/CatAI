#!/usr/bin/env bash
set -euo pipefail
out=$(printf '/compile\n/test\n/verify\n/verify status\n/diagnostics\n/diagnostics clear\n/report\n/exit\n' | "$1" --interactive --no-color 2>&1)
grep -q 'Select /patch snapshot PATH first' <<< "$out"
grep -q 'Verification: unverified' <<< "$out"
grep -q 'Diagnostics cleared' <<< "$out"
grep -q 'requests: 0' <<< "$out"
