#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ctest --test-dir "$ROOT/build" --output-on-failure --no-tests=error
