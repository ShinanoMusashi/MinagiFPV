#!/bin/bash
# Synchronized wipe of two recordings of the same inputs. Both films keep their original framing.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof Preview
export PATH="/opt/homebrew/bin:$PATH"
for f in Preview/Old/Minagi.mp4 Preview/Minagi.mp4; do
    [[ "$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate,nb_frames -of csv=p=0 "$f")" = '1440,810,30/1,390' ]]
done
font="${MINAGI_LABEL_FONT:-/System/Library/Fonts/Menlo.ttc}"
magick -size 240x810 xc:none \
    -fill '#111e1d55' -draw 'rectangle 118,0 121,809' \
    -fill '#ffffffd9' -draw 'rectangle 119,0 120,809' \
    -fill '#111b1ccc' -stroke '#ffffff65' -strokewidth 1 -draw 'roundrectangle 12,586 105,626 6,6' \
    -fill '#c6dacfed' -stroke '#e1f5eeaa' -draw 'roundrectangle 134,586 227,626 6,6' \
    -stroke none -font "$font" -pointsize 21 -gravity NorthWest \
    -fill '#ffffff' -annotate +27+594 'UE 01' \
    -fill '#13231c' -annotate +149+594 'UE 02' -depth 8 PNG32:Proof/Seam.png
ffmpeg -hide_banner -loglevel error -y -i Preview/Old/Minagi.mp4 -i Preview/Minagi.mp4 -i Proof/Seam.png \
    -filter_complex_threads 4 -filter_complex \
    "[0:v][1:v]blend=all_expr='if(lt(X/W,0.5+0.295*sin(T*0.966643893)),A,B)'[ab];[ab][2:v]overlay=x='round(main_w*(.5+.295*sin(t*0.966643893)))-120':y=0:eval=frame,format=yuv420p[v]" \
    -map '[v]' -an -frames:v 390 -color_primaries bt709 -colorspace bt709 -color_trc bt709 \
    -c:v libx264 -threads 5 -preset fast -crf 15 -g 15 -bf 0 -movflags +faststart Proof/Compare.mp4
mv Proof/Compare.mp4 Preview/Compare.mp4
ffmpeg -v error -y -ss 2.86 -i Preview/Compare.mp4 -frames:v 1 Preview/Passage.png
magick Preview/Passage.png -thumbnail '286x161>' -quality 91 Preview/Thumbs/Passage.jpg
ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate,nb_frames,duration -of csv=p=0 Preview/Compare.mp4
