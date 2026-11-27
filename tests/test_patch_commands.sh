#!/usr/bin/env bash
set -euo pipefail
out=$(printf '/patch\n/patch snapshot ../bad\n/patch validate\n/patch apply\n/patch reject\n/patch propose include/catai/Comfort.hpp\n/report\n/exit\n' | "$1" --interactive --no-color 2>&1)
printf '%s\n' "$out"
grep -q 'Invalid snapshot path' <<< "$out"
grep -q 'No pending proposal' <<< "$out"
grep -q 'Validate and review' <<< "$out"
grep -q 'Pending proposal discarded' <<< "$out"
grep -q 'require the direct local GGUF backend' <<< "$out"
grep -q 'requests: 0' <<< "$out"
