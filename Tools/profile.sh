#!/bin/bash
# Local UE timing only. Excludes the initial compilation, screenshots and PNG/MP4 encoding.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof
run_profile() {
    local tag="$1"
    shift
    ./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput -MinagiProfile "-Variant=$tag" "$@" > "Proof/${tag}Bench.log" 2>&1
    grep -E 'MINAGI WORLD|MINAGI ROUTE|MINAGI PROFILE' "Proof/${tag}Bench.log"
    grep -q "MINAGI PROFILE $tag frames 1860" "Proof/${tag}Bench.log"
    test "$(wc -l < "Proof/$tag.csv" | tr -d ' ')" = 1861
    if grep -aEq 'Fatal error|Failed to compile Material|LogTemp: Error:' "Proof/${tag}Bench.log";then exit 1;fi
}
for label in "$@"; do
    [[ $label =~ ^[A-Za-z0-9_]+$ ]] || exit 2
    case "$label" in Grove*) run_profile "$label" -MinagiGrove;; *) run_profile "$label";; esac
done
if [[ $# = 0 ]]; then run_profile Retest; run_profile GroveRetest -MinagiGrove;fi
