#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."

action=${1:-}
run_id=${2:-}
if [[ ! $run_id =~ ^[A-Za-z0-9][A-Za-z0-9_-]*$ ]]; then
    echo "Usage: bash experiments/run.sh record RUN_ID [PORT] [record options]" >&2
    echo "       bash experiments/run.sh analyze RUN_ID" >&2
    exit 2
fi
shift 2

case "$action" in
    record)
        port=${ESPPORT:-/dev/ttyUSB0}
        if [[ $# -gt 0 && $1 != --* ]]; then
            port=$1
            shift
        fi
        idf.py -p "$port" monitor 2>&1 |
            python3 experiments/record_run.py "$run_id" --mode real "$@"
        ;;
    analyze)
        if (( $# != 0 )); then
            echo "Usage: bash experiments/run.sh analyze RUN_ID" >&2
            exit 2
        fi
        python3 experiments/analyze_latency.py "data/raw/$run_id.log" \
            --csv "data/processed/${run_id}_summary.csv" \
            --haptic-csv "data/processed/${run_id}_haptic.csv"
        ;;
    *)
        echo "Choose record or analyze." >&2
        exit 2
        ;;
esac
