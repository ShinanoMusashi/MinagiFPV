#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tag=${1:-Paving}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || exit 2
mkdir -p Proof
log="Proof/${tag}Views.log"
options=()
if [[ ${2:-} == link ]]; then options+=(-PavingLink);fi
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput -MinagiViews -PavingViews "-Variant=$tag" ${options[@]+"${options[@]}"} > "$log" 2>&1
if grep -aE 'Fatal error|Failed to compile Material|LogTemp: Error:|error: expected|LogShaderCompilers: Error:|LogMaterial: Error:' "$log"; then exit 1;fi
grep -a 'MINAGI WORLD' "$log"
for n in {301..324}; do test -s "Proof/$tag/B$n.png";done
echo "24 ground views passed"
