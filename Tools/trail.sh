#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof Preview Saved/GroveFrames
if ! command -v ffmpeg >/dev/null; then export PATH="/opt/homebrew/bin:$PATH"; fi
# Trial samples one out of every 30 frames. The movie option records every step.
mode=Tour
if [[ ${1:-} == "movie" ]];then mode=Film;fi
tag=${2:-GroveTrial}
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 "-Minagi$mode" -MinagiGrove "-Variant=$tag" -UseFixedTimeStep -FPS=60 -unattended -stdout -FullStdOutLogOutput > "Proof/$tag.log" 2>&1
grep 'MINAGI TRAIL' "Proof/$tag.log" > "Proof/$tag.txt"
tail -3 "Proof/$tag.txt"
grep -q 'TRAIL 1860' "Proof/$tag.txt"
if grep -Eq 'hits [1-9]' "Proof/$tag.txt"; then exit 1; fi
if [[ $mode = Film ]];then
 ffmpeg -v error -y -framerate 60 -i Saved/GroveFrames/%04d.png -frames:v 1860 -an -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:v libx264 -preset fast -crf 16 -movflags +faststart Preview/UnderLeaves.mp4
 ffprobe -v error -select_streams v:0 -show_entries stream=width,height,nb_frames,duration,r_frame_rate Preview/UnderLeaves.mp4
fi
