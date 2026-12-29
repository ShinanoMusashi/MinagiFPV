#!/bin/bash
# Local project for the V3 tour and fixed waiting room. Does not write to the original Content.
set -euo pipefail
cd "$(dirname "$0")/../.."
film="$PWD/Preview/FilmV3"
stage="$PWD/Proof/FlightCut3"
if [[ ! -e "$stage" ]]; then
    mkdir -p "$stage"/{Tools,Proof,Cut}
    touch "$stage/.minagi-assembly"
    cp -cR Config Content Source MinagiFPV.uproject "$stage/"
    sed -i '' 's/r.ScreenPercentage=90/r.ScreenPercentage=100/' "$stage/Config/DefaultEngine.ini"
    cp Tools/{build,ue}.sh "$stage/Tools/"
fi
[[ -f "$stage/.minagi-assembly" ]] || { echo "播放目录已有其他项目，请检查 $stage"; exit 2; }
if [[ ! -s "$stage/Art/Remap.json" || ! -s "$stage/Content/Textures/T_AkiLake.uasset" ]]; then
    mkdir -p "$stage/Art" "$stage/Content/Studies"
    cp -c "$film/Source/Assets/Textures/"*.uasset "$stage/Content/Textures/"
    cp -c "$film/Source/Assets/Studies/"*.uasset "$stage/Content/Studies/"
    cp -c "$film/Source/Assets/Art/"{Frames.json,Aki*.png} "$stage/Art/"
    /opt/homebrew/bin/python3.12 -B "$film/Source/panels.py"
fi
cd "$stage"
need=0
for f in WeatherTrip.inl Study.inl;do
    if ! cmp -s "$film/Source/$f" "Source/MinagiFPV/$f";then
        cp "$film/Source/$f" Source/MinagiFPV/
        need=1
    fi
done
cmp -s "$film/Source/Live.csv" Live.csv || cp "$film/Source/Live.csv" .
if [[ ! -s Binaries/Mac/libUnrealEditor-MinagiFPV.dylib || "$need" = 1 || Source/MinagiFPV/WeatherTrip.inl -nt Binaries/Mac/libUnrealEditor-MinagiFPV.dylib || Source/MinagiFPV/Study.inl -nt Binaries/Mac/libUnrealEditor-MinagiFPV.dylib ]]; then
    ./Tools/build.sh
fi
if [[ "${1:-}" = "--build" ]];then exit 0;fi
if [[ "${1:-}" = "--play" ]];then
    echo "水凪駅   /   自由试飞    Space 起飞    Tab 设置    R 复飞"
    echo "本副本使用独立设置。首次使用实体遥控器时请先检查校准。"
    shift
    mkdir -p Saved
    exec ./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -stdout "-ExecCmds=t.MaxFPS 60" "$@" > Saved/LastFlight.log 2>&1
fi
echo "水凪駅   /   V3  /  114 秒航线    ← → 切换两趟飞行    Esc 结束"
echo "游戏内重飞会保留原生天气切换。影片的字幕、转场和分解镜头请看 MP4。"
args=(-game -windowed -ForceRes -ResX=1440 -ResY=810 -WeatherFilm -FlyAlong -UseFixedTimeStep -FPS=60 -Variant=LiveTour -stdout)
if [[ "${1:-}" = "--check" ]];then args+=(-RenderOffScreen -NoSound -unattended -CheckRoute -FullStdOutLogOutput -ResX=640 -ResY=360);fi
exec ./Tools/ue.sh "${args[@]}" > Tour.log 2>&1
