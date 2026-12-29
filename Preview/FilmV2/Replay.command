#!/bin/bash
# Local read-only tour of the flight takes. Make a separate UE project for playback.
set -euo pipefail
cd "$(dirname "$0")/../.."
film="$PWD/Preview/FilmV2"
stage="$PWD/Proof/FlightCut2"
echo "水凪駅   /   V2  /  114 秒航线    ← → 切换两趟飞行    Esc 结束"
echo "游戏内重飞会保留原生天气切换。电影版的字幕、调色与转场请看 MP4。"
if [[ ! -e "$stage" ]]; then
    mkdir -p "$stage/Tools"
    cp -cR Config Content Source MinagiFPV.uproject "$stage/"
    sed -i '' 's/r.ScreenPercentage=90/r.ScreenPercentage=100/' "$stage/Config/DefaultEngine.ini"
    cp Tools/{build,ue}.sh "$stage/Tools/"
    cp "$film/Source/WeatherTrip.inl" "$stage/Source/MinagiFPV/WeatherTrip.inl"
    cp "$film/Source/Live.csv" "$stage/"
    touch "$stage/.minagi-flow"
fi
[[ -f "$stage/.minagi-flow" ]] || { echo "播放目录已有其他项目，请检查 $stage"; exit 2; }
cd "$stage"
if [[ ! -s Binaries/Mac/libUnrealEditor-MinagiFPV.dylib ]]; then
    ./Tools/build.sh
fi
if [[ "${1:-}" = "--build" ]];then exit 0;fi
args=(-game -windowed -ForceRes -ResX=1440 -ResY=810 -WeatherFilm -FlyAlong -UseFixedTimeStep -FPS=60 -Variant=LiveTour -stdout)
if [[ "${1:-}" = "--check" ]];then args+=(-RenderOffScreen -NoSound -unattended -CheckRoute -FullStdOutLogOutput -ResX=640 -ResY=360);fi
exec ./Tools/ue.sh "${args[@]}" > Tour.log 2>&1
