#!/bin/bash
# Standalone tests, in-game flight check or a stereo flight capture.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
mode=${1:-logic}
tag=${2:-FlightLocal}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || { echo "Use an alphanumeric tag"; exit 2; }
args=()
case "$mode" in
  logic) ;;
  check) cmd=-FlightCheck ;;
  capture) cmd=-FlightCapture; args=(--capture) ;;
  *) echo "Use logic, check or capture followed by a new take name"; exit 2 ;;
esac
mkdir -p Proof
"${CXX:-clang++}" -O2 -std=c++20 -Wall -Wextra -Werror ${RC_SANITIZE:-} Tools/flight_test.cpp -o Proof/flight_test
Proof/flight_test
if [[ "$mode" = logic ]]; then exit 0; fi
p="Proof/$tag"
for file in "$p" "$p.log" "$p.mp4"; do
    if [[ -e "$file" ]]; then echo "Choose another take name"; exit 2; fi
done
mkdir "$p"
./Tools/build.sh > "$p/build.log" 2>&1 || { tail -30 "$p/build.log"; exit 1; }
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -RenderOffScreen -unattended -stdout \
    -FullStdOutLogOutput "-Variant=$tag" -UseFixedTimeStep -FPS=60 -NoSound "$cmd" > "$p.log" 2>&1 || {
    grep -aE 'MINAGI FLIGHT TEST .*FAIL|MINAGI FLIGHTQA|Fatal error|Error:' "$p.log" | tail -18
    exit 1
}
python3 -B Tools/flight_verify.py "$p" ${args[@]+"${args[@]}"}
[[ "$mode" = capture ]] || exit 0
credits=$(printf '%s\n\n' "UE 5.9 engine capture with simulated RC sticks. Original splash and bubbles by OpenAI Sound, processed and mixed by Minagi. No music in this preview."
cat Content/Flight/RotorCredits.txt
printf '\n'
sed '/^"雨後/,$d' Content/Flight/FieldCredits.txt)
ffmpeg -nostdin -n -loglevel error -framerate 30 -i "$p/%04d.png" -f f32le -ar 48000 -ac 2 -i "$p/mixer.f32" \
    -f ffmetadata -i Preview/Flight27/Chapters.ffmeta -map_metadata 2 -map_chapters 2 -metadata "comment=$credits" \
    -map 0:v:0 -map 1:a:0 -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p \
    -vf scale=out_color_matrix=bt709 -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
    -c:a aac -b:a 192k -af 'afade=t=in:d=0.08,afade=t=out:st=27.53:d=0.46' -movflags +faststart "$p.mp4"
ffmpeg -nostdin -v error -xerror -i "$p.mp4" -f null -
echo "$p.mp4"
