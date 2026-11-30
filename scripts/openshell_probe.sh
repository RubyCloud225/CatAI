#!/usr/bin/env bash
# Operator-only smoke test. Never called by model output or CatAI inference.
set -euo pipefail
command -v openshell >/dev/null || { echo 'OpenShell not installed; tools remain locked.' >&2; exit 1; }
[[ $# == 1 && ( $1 == catai-probe || $1 == catai-dev || $1 == catai-analysis ) ]] || { echo 'Usage: bash scripts/openshell_probe.sh catai-probe|catai-dev|catai-analysis' >&2; exit 2; }
name=$1
openshell --version
openshell sandbox get "$name"
echo 'Review effective policy before proceeding: no provider, mounts, host credentials, or network rules; hard_requirement Landlock.'
read -r -p 'Type PROBE to run fixed synthetic checks in this disposable sandbox: ' confirmation
[[ $confirmation == PROBE ]] || exit 2
openshell sandbox exec -n "$name" --timeout 20 --no-tty -- /bin/sh -eu -c '
  test "$(id -u)" != 0
  test -d /sandbox
  f=$(mktemp /sandbox/catai-probe.XXXXXX)
  trap '\''rm -f "$f"'\'' EXIT
  printf "%s\n" catai-probe > "$f"
  test "$(cat "$f")" = catai-probe
  if touch /etc/catai-probe 2>/dev/null; then rm -f /etc/catai-probe; echo "FAIL: system write allowed"; exit 1; fi
  echo "PASS: nonroot, workspace read/write, system write denied"
'
echo 'Partial smoke checks only. Network, host isolation, symlink and resource tests remain mandatory. CatAI tools remain LOCKED.'
