#!/bin/bash
# Package real UE views into the card atlas. No external artwork or generated mockups.
set -euo pipefail
cd "$(dirname "$0")/.."
p="Proof/${1:-WeatherReview}"
export PATH="/opt/homebrew/bin:$PATH"
mkdir -p Tools/Weather
magick montage "$p"/{Lake00,Lake01,Lake02,Lake10,Lake11,Lake12,Station20,Station21,Station22}.png \
    -tile 3x3 -geometry '256x144+0+0' -background '#0c1d1f' miff:- | \
    magick - -gravity NorthWest -background '#0c1d1f' -extent 1024x576 -strip -depth 8 PNG24:Tools/Weather/T_WeatherViews.png
./Tools/ue.sh -run=pythonscript "-script=$PWD/Tools/weather_atlas.py" -unattended -nullrhi -stdout -FullStdOutLogOutput
