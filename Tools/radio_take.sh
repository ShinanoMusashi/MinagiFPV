#!/bin/bash
# Reproduce the two input checks, preview, full take or an unrecorded timing run.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
tag=${1:-RadioLocal}
kind=${2:-check}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || { echo "Use an alphanumeric take label"; exit 2; }
p="Proof/$tag"
for file in "$p" "$p.log" "$p.mp4" ;do
    if [[ -e "$file" ]]; then echo 'Choose a new take name'; exit 2; fi
done
args=(-UseFixedTimeStep -FPS=60)
case "$kind" in
  check) args+=(-RadioCheck) ;;
  hardware) args=(-RadioHardware -RadioDesk "-ExecCmds=t.MaxFPS 60") ;;
  preview) args+=(-RadioFilm -RadioFramesOnly -RenderOffScreen) ;;
  movie) args+=(-RadioFilm -RenderOffScreen) ;;
  perf) args=(-RadioTiming "-ExecCmds=t.MaxFPS 60" "-MasterGain=${MINAGI_MONITOR_LEVEL:-0.055}" -MinagiMeter) ;;
  *) echo 'Use check, hardware, preview, movie or perf'; exit 2 ;;
esac
mkdir -p "$p"
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput "-Variant=$tag" "${args[@]}" > "$p.log" 2>&1
grep -aE 'MINAGI (RADIO|RCQA|MIXER|RC TEST .*FAIL)' "$p.log"
if grep -aEq 'Fatal error|Failed to compile Material|Log(Temp|Material|ShaderCompilers): Error:|RC TEST .*FAIL|Ensure condition failed' "$p.log"; then exit 1;fi
grep -aEq 'MINAGI RCQA .+ checks=[0-9]+ failed=0' "$p.log"
case "$kind" in
  check|hardware) exit 0 ;;
  preview|perf) python3 -B Tools/radio_verify.py "$p";exit 0 ;;
esac
for ((n=0;n<2520;n++)); do printf -v file '%s/%04d.png' "$p" "$n"; test -s "$file";done
python3 -B Tools/radio_verify.py "$p" --encode

