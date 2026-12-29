#!/bin/bash
# Render the calibrated angles at a common aspect ratio. The flight HUD/filter are disabled.
set -euo pipefail
cd "$(dirname "$0")/.."
tag="${1:-Inspection}"
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || exit 2
mkdir -p Proof
log="Proof/${tag}Plates.log"
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=900 -unattended -stdout -FullStdOutLogOutput -MinagiViews "-Variant=$tag" > "$log" 2>&1
if grep -aE 'Fatal error|Failed to compile Material|LogTemp: Error:|error: expected|LogShaderCompilers: Error:|LogMaterial: Error:' "$log"; then exit 1;fi
grep -a 'MINAGI WORLD' "$log"
test "$(grep -ac 'Tracing Screenshot .*1440 x 900' "$log")" = 36
for n in 005 006 066 067 080 086 088 108 116 153 154 158 167 179 186 187 {201..220};do
    test -s "Proof/$tag/B$n.png"
done
echo "36 calibrated views passed"
