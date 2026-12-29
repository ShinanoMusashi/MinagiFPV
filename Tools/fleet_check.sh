#!/bin/bash
# Sign-off for Minagi 02.8. Uses a disposable radio profile and never reads live sticks.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
mode=${1:-logic}
tag=${2:-FleetLocal}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || { echo "Choose an alphanumeric take name"; exit 2; }
flags=()
verify=()
case "$mode" in
    logic) ;;
    check) flags=(-FleetCheck) ;;
    timing) flags=(-FleetCheck -FleetTiming); verify=(--timing) ;;
    capture) flags=(-FleetCapture); verify=(--capture) ;;
    rain) flags=(-FleetCheck -DiveCheck -SkySet=1 -DayPart=2) ;;
    snow) flags=(-FleetCheck -DiveCheck -SkySet=2 -DayPart=1) ;;
    bare) flags=(-FleetCheck -DiveCheck -BareLake) ;;
    *) echo "Usage: $0 logic|check|timing|capture|rain|snow|bare [new_take]"; exit 2 ;;
esac
mkdir -p Proof
"${CXX:-clang++}" -O2 -std=c++20 -Wall -Wextra -Werror ${RC_SANITIZE:-} Tools/airframe_test.cpp -o Proof/airframe_test
Proof/airframe_test
[[ "$mode" != logic ]] || exit 0
p="Proof/$tag"
for file in "$p" "$p.log"; do
    if [[ -e "$file" ]]; then echo "Choose a new take name"; exit 2; fi
done
mkdir "$p"
./Tools/build.sh > "$p/build.log" 2>&1 || { tail -28 "$p/build.log"; exit 1; }
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -RenderOffScreen -unattended -stdout \
    -FullStdOutLogOutput "-Variant=$tag" -UseFixedTimeStep -FPS=60 -NoSound "${flags[@]}" > "$p.log" 2>&1 || {
    grep -aE 'FLEET TEST .*FAIL|FLEET END|DIP END|Failed to compile Material|Fatal error|Error:' "$p.log" | tail -20
    exit 1
}
python3 -B Tools/fleet_verify.py "$p" ${verify[@]+"${verify[@]}"}
if [[ "$mode" == capture ]]; then
    python3 -B Tools/fleet_media.py "$p" "$p/review"
fi
