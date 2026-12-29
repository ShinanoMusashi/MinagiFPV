#!/bin/bash
# Wipe two equally timed, full-size UE recordings with an unobtrusive legend.
# No scaling, speed changes, smoothing or interpolated frames.
set -euo pipefail
cd "$(dirname "$0")/.."
old="${1:-LakeBase}"; current="${2:-LakeClear}"; title="${3:-LakeWipe}"
for key in "$old" "$current" "$title"; do [[ "$key" =~ ^[a-zA-Z0-9_]+$ ]]; done
for key in "$old" "$current"; do
    movie="Proof/$key.mp4"
    test "$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate,nb_frames -of csv=p=0 "$movie")" = '1440,810,60/1,1860'
    sed -n 's/^.*MINAGI TRAIL //p' "Proof/$key.txt" > "Proof/$key.route"
    test "$(wc -l <"Proof/$key.route" | tr -d ' ')" = 32
    test "$(grep -c 'hits 0' "Proof/$key.route")" = 32
done
cmp "Proof/$old.route" "Proof/$current.route"
font="${MINAGI_LABEL_FONT:-/System/Library/Fonts/Menlo.ttc}"
magick -size 288x810 xc:none \
    -fill '#0a161c65' -draw 'rectangle 142,0 145,809' \
    -fill '#fffff7d4' -draw 'rectangle 143,0 144,809' \
    -stroke '#e0ebdd74' -strokewidth 1 -fill '#102324d6' -draw 'roundrectangle 26,30 130,65 4,4' \
    -fill '#d5e3d7f0' -draw 'roundrectangle 157,30 274,65 4,4' \
    -stroke none -font "$font" -pointsize 19 -gravity NorthWest \
    -fill '#f3f1df' -annotate +49+36 'UE 02' \
    -fill '#0e2520' -annotate +174+36 'UE 02.1' -depth 8 "PNG32:Proof/$title.png"
ffmpeg -v error -nostdin -n -i "Proof/$old.mp4" -i "Proof/$current.mp4" -i "Proof/$title.png" \
    -filter_complex_threads 4 -filter_complex \
    "[0:v][1:v]blend=all_expr='if(lt(X/W,0.5+0.377*cos(T*1.43+0.515)),A,B)'[ab];[ab][2:v]overlay=x='2*round(main_w*(0.5+0.377*cos(t*1.43+0.515))/2)-144':y=0:eval=frame,format=yuv420p[v]" \
    -map '[v]' -an -frames:v 1860 -color_primaries bt709 -colorspace bt709 -color_trc bt709 \
    -c:v libx264 -threads 6 -preset fast -crf 14 -g 30 -bf 0 -movflags +faststart "Proof/$title.mp4"
ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate,nb_frames,duration -of csv=p=0 "Proof/$title.mp4"
