#!/bin/bash
# Render the real level with the project's UE 5.9 on Metal. All captures go to a new proof folder.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
tag=${1:-WeatherLocal}
action=${2:-check}
[[ "$tag" =~ ^[a-zA-Z0-9_]+$ ]] || { echo "Choose an alphanumeric folder name";exit 2; }
out="Proof/$tag"
[[ ! -e "$out" && ! -e "$out.log" ]] || { echo "Choose a new proof folder name"; exit 2; }
mkdir -p "$out"
fixed=(-UseFixedTimeStep -FPS=60 -NoSound)
size=(-ResX=1440 -ResY=810)
case "$action" in
  check) fixed+=(-WeatherCheck) ;;
  views) fixed+=(-WeatherViews);size=(-ResX=1600 -ResY=900) ;;
  contact) fixed+=(-WeatherFilm -WeatherSample) ;;
  movie) fixed+=(-WeatherFilm);size=(-ResX=1600 -ResY=900) ;;
  bench) fixed=(-WeatherBench "-ExecCmds=t.MaxFPS 60" -MasterGain=0.04 -MinagiMeter) ;;
  *) echo "Modes are check, views, contact, movie and bench";exit 2 ;;
esac
./Tools/ue.sh -game -windowed -ForceRes "${size[@]}" -RenderOffScreen -unattended -stdout -FullStdOutLogOutput \
 -Variant="$tag" -abslog="$PWD/Proof/$tag.engine.log" "${fixed[@]}" > "$out.log" 2>&1
python3 -B Tools/weather_verify.py "$tag" "$action"
