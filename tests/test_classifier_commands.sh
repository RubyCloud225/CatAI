#!/usr/bin/env bash
set -euo pipefail
out=$(printf '/classify\n/classify What is FIFO?\n/classify Write a thread-safe FIFO queue\n/report\n/exit\n' | "$1" --interactive --no-color 2>&1)
grep -Fq 'Last task: none' <<< "$out"
grep -Fq 'conversation | complexity: simple | suggested reasoning: 256' <<< "$out"
grep -Fq 'coding | complexity: complex | suggested reasoning: 1024' <<< "$out"
grep -Fq 'requests: 0' <<< "$out"
