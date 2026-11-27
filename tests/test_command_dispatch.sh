#!/usr/bin/env bash
set -euo pipefail
out=$(printf '  /session save aurora\r\n\t/session new \r\n /session load missing\r\n /unknown\r\n /paste\r\nline one\r\n/session save ignored\r\n/cancel\r\n /report\r\n /exit\r\n' | "$1" --interactive --no-color 2>&1)
printf '%s\n' "$out"
grep -q 'No enabled conversation to save' <<< "$out"
grep -q 'Conversation cleared' <<< "$out"
grep -q 'Unknown command' <<< "$out"
grep -q 'Paste discarded' <<< "$out"
grep -q 'requests: 0' <<< "$out"

grep -Fq "[CatAI: ERROR] No enabled conversation to save" <<< "$out"
grep -Fq "[CatAI: SUCCESS] Conversation cleared" <<< "$out"
