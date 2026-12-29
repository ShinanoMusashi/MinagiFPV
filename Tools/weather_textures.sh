#!/bin/bash
# Engine texture conversion only. The entire source photo is kept, sampled in
# normalized UVs from the sky material. No resynthesis of the lunar surface.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
mkdir -p Tools/Weather
for name in Gaia Luna Squall;do
  dims=4096x2048
  if [ "$name" = Luna ];then dims=2048x2048;fi
  magick "SourceArt/Weather/$name.jpg" -colorspace sRGB -resize "${dims}!" -depth 8 -strip "PNG24:Tools/Weather/$name.png"
done
./Tools/ue.sh -run=pythonscript "-script=$PWD/Tools/weather_textures.py" -unattended -nullrhi -stdout -FullStdOutLogOutput
