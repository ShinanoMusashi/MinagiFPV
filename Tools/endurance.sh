#!/bin/bash
# One continuous window, no captures or per-lap reloads.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof
tag="${1:-GroveLong}"
laps="${2:-4}"
[[ "$tag" =~ ^[a-zA-Z0-9_]+$ && "$laps" =~ ^([1-9]|1[0-2])$ ]] || exit 2
log="Proof/${tag}Bench.log"
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput \
    -MinagiProfile -MinagiGrove "-Laps=$laps" "-Variant=$tag" > "$log" 2>&1
grep -qF "MINAGI PROFILE $tag frames $((1860*laps)) " "$log"
[[ "$(grep -c 'MINAGI ROUTE .* contacts 0' "$log")" = "$((4*laps))" ]]
if grep -aqE 'Fatal error|Failed to compile Material|LogTemp: Error:' "$log"; then exit 1; fi
python3 -B Tools/summary.py "$tag"
