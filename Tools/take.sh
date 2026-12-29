#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof Preview Saved/FlightFrames
if ! command -v ffmpeg >/dev/null; then export PATH="/opt/homebrew/bin:$PATH"; fi
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -MinagiFilm -UseFixedTimeStep -FPS=30 -unattended -stdout -FullStdOutLogOutput > Proof/take.log 2>&1
grep 'MINAGI FILM' Proof/take.log | tee Proof/take.txt
grep -q 'MINAGI FILM 390' Proof/take.txt
if grep -Eq 'hits [1-9]' Proof/take.txt; then exit 1; fi
ffmpeg -v error -y -framerate 30 -i Saved/FlightFrames/%04d.png -frames:v 390 -an -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -color_primaries bt709 -colorspace bt709 -color_trc bt709 -c:v libx264 -preset fast -crf 16 -g 15 -bf 0 -movflags +faststart Preview/Minagi.mp4
ffprobe -v error -select_streams v:0 -show_entries stream=width,height,nb_frames,duration,r_frame_rate Preview/Minagi.mp4
