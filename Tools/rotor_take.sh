#!/bin/bash
# Reproducible 60 Hz inputs, camera, field simulation and 800 stereo
# samples per frame. Use profile.sh for realtime performance measurements.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
tag=${1:-RotorTake}
type=${2:-tour}
scene=${3:-flight}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || exit 2
args=(-MinagiDownwash -UseFixedTimeStep -FPS=60)
case "$type" in
    movie) args+=(-MinagiFilm);;
    tour) args+=(-MinagiTour);;
    *) echo 'use movie or tour';exit 2;;
esac
frames=1860
case "$scene" in
    flight) ;;
    listen) args+=(-MinagiFieldTour);frames=3240;;
    throttle) args+=(-MinagiThrottle);frames=840;;
    still) args+=(-MinagiStill);;
    close) args+=(-MinagiHold -MinagiShort);frames=480;;
    control) args+=(-MinagiHold -MinagiShort -MinagiStill);frames=480;;
    survey) args+=(-MinagiHold);frames=1920;;
    *) echo 'use flight, listen, throttle, still, close, control or survey';exit 2;;
esac
p="Proof/$tag"
if [[ -e "$p" || -e "$p.log" || -e "$p.mp4" || -e "$p.mp3" ]];then echo "Choose a fresh take label";exit 2;fi
mkdir -p "$p"
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput "-Variant=$tag" "${args[@]}" "${@:4}" > "$p.log" 2>&1
grep -aE 'MINAGI (AIR |FIELD|WAKE)' "$p.log"
grep -q "MINAGI WAKE frames $frames stereo $((frames*800)) saved 1" "$p.log"
if grep -aEq 'Fatal error|Failed to compile Material|Log(Temp|Material|ShaderCompilers): Error:|hits [1-9]' "$p.log";then exit 1;fi
test "$(wc -c < "$p/mixer.f32" | tr -d ' ')" = "$((frames*6400))"
test "$(wc -l < "$p/flight.csv" | tr -d ' ')" = "$((frames+1))"
meta="Rotor audio adapted from The Sound of Drone Racing (LOUDNESS WARNING) by DV8 Racing, CC BY 3.0 https://creativecommons.org/licenses/by/3.0/ Original https://www.youtube.com/watch?v=See1PJCPW4k — excerpted, EQ, loop and real-time pitch/level changes."
fade=0.14
if [[ $scene == listen ]]; then
    meta="$meta  $(cat Content/Flight/FieldCredits.txt)"
    fade=1.8
fi
if [[ $scene == throttle ]]; then
    ffmpeg -nostdin -loglevel warning -f f32le -ar 48000 -ac 2 -i "$p/mixer.f32" \
        -af "afade=t=out:st=13.86:d=0.14" -c:a libmp3lame -b:a 256k \
        -metadata title="Minagi FPV / motor load" -metadata comment="$meta" "$p.mp3"
fi
if [[ $type != movie ]]; then exit 0;fi
for ((n=0;n<frames;n++));do printf -v path '%s/%04d.png' "$p" "$n";test -s "$path";done
ffmpeg -nostdin -loglevel warning -framerate 60 -i "$p/%04d.png" -f f32le -ar 48000 -ac 2 -i "$p/mixer.f32" \
    -vf "scale=iw:ih:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p" \
    -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 16 -g 60 -bf 3 -threads 6 \
    -af "afade=t=out:st=$(awk -v n=$frames -v f=$fade 'BEGIN{print n/60-f}'):d=$fade" -c:a aac -b:a 224k -ar 48000 \
    -metadata title="Minagi FPV / $scene" -metadata comment="$meta" -movflags +faststart "$p.mp4"
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,duration,nb_frames,sample_rate,channels -of compact "$p.mp4"
