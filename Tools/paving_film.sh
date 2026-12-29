#!/bin/bash
# Capture an uninterrupted engine pass. The survey mode requests only two frames
# per second, while the movie records every 1/60 s simulation step after warmup.
set -euo pipefail
cd "$(dirname "$0")/.."
tag=${2:-PaveTrial}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || exit 2
mode=Tour
if [[ ${1:-} == movie ]];then mode=Film;fi
opts=()
if [[ ${3:-} == link ]];then opts+=(-PavingLink);fi
dir="Proof/$tag"
mkdir -p "$dir"
if [[ -e "$dir/0000.png" || -e "$dir.mp4" ]];then echo "Choose a fresh take label";exit 2;fi
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 "-Minagi$mode" -MinagiPaving "-Variant=$tag" ${opts[@]+"${opts[@]}"} -UseFixedTimeStep -FPS=60 -unattended -stdout -FullStdOutLogOutput > "$dir.log" 2>&1
grep -a 'MINAGI TRAIL' "$dir.log" > "$dir.txt"
tail -3 "$dir.txt"
grep -q 'TRAIL 1860' "$dir.txt"
if grep -aEq 'Failed to compile Material|LogMaterial: Error:|Fatal error|LogTemp: Error:|LogShaderCompilers: Error:|hits [1-9]' "$dir.log";then exit 1;fi
if [[ $mode == Film ]];then
    export PATH="/opt/homebrew/bin:$PATH"
    for ((n=0;n<1860;n++));do printf -v path '%s/%04d.png' "$dir" "$n";test -s "$path";done
    ffmpeg -v error -n -framerate 60 -i "$dir/%04d.png" -frames:v 1860 -an -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:v libx264 -threads 7 -preset fast -crf 15 -g 30 -bf 0 -movflags +faststart "$dir.mp4"
    ffprobe -v error -select_streams v:0 -show_entries stream=width,height,nb_frames,duration,r_frame_rate "$dir.mp4"
    test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$dir.mp4")" = 1860
else
    for ((n=0;n<1860;n+=30));do printf -v path '%s/%04d.png' "$dir" "$n";test -s "$path";done
fi
