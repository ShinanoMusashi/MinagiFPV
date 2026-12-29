#!/bin/bash
# Local UE timing only. Excludes the initial compilation, screenshots and PNG/MP4 encoding.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof
laps=${MINAGI_LAPS:-1}
[[ "$laps" =~ ^([1-9]|1[0-2])$ ]] || { echo "MINAGI_LAPS must be 1–12" >&2; exit 2; }
frames=$((1860 * laps))
extra=()
if [[ ${MINAGI_TARGET:-0} = 60 ]]; then
    extra+=("-ExecCmds=t.MaxFPS 60")
elif [[ ${MINAGI_TARGET:-0} != 0 ]]; then
    echo "Use MINAGI_TARGET=60 for the additional paced test, or leave it unset" >&2
    exit 2
fi
run_profile() {
    local tag="$1"
    shift
    local audio=()
    if [[ ${MINAGI_LISTEN:-0} = 1 ]];then
        audio+=(-MinagiMeter "-RotorGain=${MINAGI_TEST_GAIN:-0.30}" "-MasterGain=${MINAGI_MONITOR_LEVEL:-0.10}")
    fi
    ./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput -MinagiProfile "-Variant=$tag" "-Laps=$laps" ${extra[@]+"${extra[@]}"} ${audio[@]+"${audio[@]}"} "$@" > "Proof/${tag}Bench.log" 2>&1
    grep -E 'MINAGI WORLD|MINAGI ROUTE|MINAGI PROFILE' "Proof/${tag}Bench.log"
    grep -q "MINAGI PROFILE $tag frames $frames " "Proof/${tag}Bench.log"
    if [[ ${MINAGI_TARGET:-0} = 60 ]]; then
        grep -q "MINAGI SETTING t.MaxFPS 60" "Proof/${tag}Bench.log"
    fi
    test "$(wc -l < "Proof/$tag.csv" | tr -d ' ')" = "$((frames+1))"
    if grep -aEq 'Fatal error|Failed to compile Material|LogTemp: Error:' "Proof/${tag}Bench.log";then exit 1;fi
}
for label in "$@"; do
    [[ $label =~ ^[A-Za-z0-9_]+$ ]] || exit 2
    case "$label" in Quiet*) run_profile "$label" -MinagiDownwash -MinagiMotorOnly;; Still*) run_profile "$label" -MinagiDownwash -MinagiStill;; Air*) run_profile "$label" -MinagiDownwash;; Pave*) run_profile "$label" -MinagiPaving;; Grove*) run_profile "$label" -MinagiGrove;; *) run_profile "$label";; esac
done
if [[ $# = 0 ]]; then run_profile Retest; run_profile GroveRetest -MinagiGrove;fi
