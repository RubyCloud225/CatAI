#!/usr/bin/env bash
set -euo pipefail
out=$(printf '/strategy on\n/strategy off\n/strategy learn\n/report\n/exit\n' | "$1" --interactive --no-color 2>&1)
grep -q 'Strategy retrieval requires direct GGUF backend' <<< "$out"
grep -q 'Strategy retrieval: off' <<< "$out"
grep -q 'No verified FIFO repair in this session' <<< "$out"
grep -q 'requests: 0' <<< "$out"
