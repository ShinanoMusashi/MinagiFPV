#!/bin/bash
# Reproduce the outdoor / waiting room / outdoor A-B-A take with just the UE rain bus.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
mkdir -p Proof Preview/Weather
clang++ -std=c++20 -O2 Tools/weather_audio_test.cpp -o Proof/MinagiRainCheck
Proof/MinagiRainCheck Proof/WeatherDoor.f32 | tee Proof/RainTest.log
ffmpeg -nostdin -y -hide_banner -loglevel error -f f32le -ar 48000 -ac 2 -i Proof/WeatherDoor.f32 \
    -af 'volume=7.3dB,afade=t=in:st=0:d=0.18,afade=t=out:st=12.65:d=0.35' \
    -c:a pcm_s16le -ar 48000 -ac 2 -metadata title='水凪站 · 雨过屋檐' \
    -metadata artist='Minagi FPV / rain recorded by kvgarlic' Preview/Weather/UnderEaves.wav

