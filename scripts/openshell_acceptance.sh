#!/usr/bin/env bash
# Operator-only preliminary acceptance; never unlocks tools.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
[[ $# == 1 && ( $1 == catai-probe || $1 == catai-dev || $1 == catai-analysis ) ]] || { echo 'Usage: bash scripts/openshell_acceptance.sh catai-probe|catai-dev|catai-analysis' >&2; exit 2; }
bash "$ROOT/scripts/openshell_probe.sh" "$1"
# Check alternate paths to a read-only location. Ordinary Unix permissions may
# also deny this operation; independent enforcement evidence is still required.
openshell sandbox exec -n "$1" --timeout 20 --no-tty -- /bin/sh -eu -c '
 d=$(mktemp -d /sandbox/catai-acceptance.XXXXXX)
 trap '\''rm -rf "$d"'\'' EXIT
 ln -s /etc "$d/outside"
 if touch "$d/outside/catai-acceptance-$$" 2>/dev/null; then rm -f "$d/outside/catai-acceptance-$$"; echo "FAIL: symlink write allowed"; exit 1; fi
 if touch /sandbox/../etc/catai-acceptance-$$ 2>/dev/null; then rm -f /sandbox/../etc/catai-acceptance-$$; echo "FAIL: traversal write allowed"; exit 1; fi
 echo "PASS: symlink and traversal writes denied (not independent policy proof)"
'
echo 'PARTIAL acceptance only: verify synthetic readable canary, controlled egress, host isolation, effective policy, process/memory ceilings and lost gateway separately. Tools remain LOCKED.'
