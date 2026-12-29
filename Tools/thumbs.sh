#!/bin/bash
# Small previews leave enough GPU memory for flying in the demo with the gallery open.
set -euo pipefail
cd "$(dirname "$0")/../Preview"
mkdir -p Thumbs
for f in [0-9][0-9]-*.png New/B*.png;do
    dest="$(basename "$f" .png)"
    magick "$f" -thumbnail '286x179>' -unsharp '0x0.5+0.55+0' -strip -quality 86 "Thumbs/$dest.jpg"
done
for src in Grove Minagi First Passage;do
 case "$src" in
   Grove) item=Grove.png;;
   Passage) item=Passage.png;;
   Minagi) item=02-Door.png;;
   First) item=Old/02-Door.png;;
 esac
 magick "$item" -thumbnail '286x161>' -quality 91 "Thumbs/$src.jpg"
done
# Two matched pairs for a quick offline overview. Each row shows UE 01, then UE 02.
magick montage Old/B005.png New/B005.png Old/B202.png New/B202.png \
    -thumbnail 900x -tile 2x -background "#15211c" -geometry +2+2 -quality 94 Compare.jpg
