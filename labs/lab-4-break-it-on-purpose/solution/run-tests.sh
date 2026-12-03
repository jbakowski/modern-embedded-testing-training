#!/usr/bin/env bash
# run-tests.sh - bring the environment up, run every suite, report (Lab 4).
# Exit code: 0 all green, 1 a test failed, 2 the environment would not start.
#   ./run-tests.sh                      the clean firmware
#   BUGS=-DBUG_NO_RETRY ./run-tests.sh  a planted bug: this must exit 1
set -uo pipefail
cd "$(dirname "$0")"

dc()  { docker compose "$@"; }
run() { dc run --rm -T tests python3 runner.py "$@"; }
act() { echo; echo "== $*"; }
fail=0
mkdir -p tests/results

act "Bring up (BUGS=${BUGS:-none})"
dc up -d --build --wait net firmware station || { dc logs; exit 2; }

act "Protocol";  run scenarios.yaml --junit results/protocol.xml || fail=1
act "Negative";  run negative.yaml  --junit results/negative.xml || fail=1
act "Reporting"; run reporting.yaml --only 200 --junit results/reporting.xml || fail=1

act "Outage: station stopped"
dc stop station
run reporting.yaml --only 210,230 --junit results/outage.xml || fail=1

act "Outage: station restarted"
dc start station
run reporting.yaml --only 220 --junit results/recovery.xml || fail=1

act "Logs"
dc logs --no-color firmware station > tests/results/logs.txt
dc down

echo
if [ "$fail" -eq 0 ]; then echo "ALL GREEN"; else echo "FAILURES: see above and tests/results/"; fi
exit "$fail"
