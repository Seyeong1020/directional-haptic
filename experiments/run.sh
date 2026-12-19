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
        if command -v idf.py >/dev/null 2>&1; then
            monitor=(idf.py -p "$port" monitor)
        elif python3 -m esp_idf_monitor --help >/dev/null 2>&1; then
            monitor=(python3 -m esp_idf_monitor --port "$port" --baud 115200
                     --target esp32s3 --disable-address-decoding --decode-coredumps disable)
        else
            echo "시리얼 모니터를 찾을 수 없습니다. ESP-IDF Python 환경을 활성화하세요." >&2
            exit 127
        fi
        "${monitor[@]}" 2>&1 |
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
