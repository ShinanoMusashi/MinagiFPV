#!/bin/bash
# Reproducible 31 second flight. Use "perf" for live frame timings,
# "preview" for four inspection frames per second and "movie" for the MP4.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="/opt/homebrew/bin:$PATH"
tag=${1:-Sports}
kind=${2:-preview}
[[ "$tag" =~ ^[A-Za-z0-9_]+$ ]] || { echo 'Use an alphanumeric take label';exit 2; }
p="Proof/$tag"
if [[ -e "$p" || -e "$p.log" || -e "$p.mp4" || -e "$p.csv" ]]; then
    echo 'Choose a fresh take label'
    exit 2
fi
args=(-UseFixedTimeStep -FPS=60)
case "$kind" in
    movie) args+=(-MinagiStuntFilm) ;;
    preview) args+=(-MinagiStuntPreview) ;;
    check) args=(-SportPractice -MinagiTrials "-ExecCmds=t.MaxFPS 60") ;;
    perf) args=(-MinagiStuntPerf "-ExecCmds=t.MaxFPS 60" -MinagiMeter "-MasterGain=${MINAGI_MONITOR_LEVEL:-0.055}") ;;
    *) echo 'Use movie, preview, check or perf';exit 2 ;;
esac
mkdir -p "$p"
./Tools/ue.sh -game -windowed -ForceRes -ResX=1440 -ResY=810 -unattended -stdout -FullStdOutLogOutput "-Variant=$tag" "${args[@]}" > "$p.log" 2>&1
grep -aE 'MINAGI (QA|STUNT|TRIAL .*FAIL|MIXER)' "$p.log"
if grep -aEq 'Fatal error|Failed to compile Material|Log(Temp|Material|ShaderCompilers): Error:|TRIAL .*FAIL|Ensure condition failed' "$p.log"; then
    echo 'UE reported an error'
    exit 1
fi
if [[ "$kind" == check ]];then
    grep -aq 'MINAGI TRIAL sports launcher actual ground defaults OK' "$p.log"
    grep -aEq 'MINAGI QA checks=[0-9]+ failed=0' "$p.log"
    exit
fi
grep -aEq 'MINAGI STUNT frames 1860 stereo [0-9]+ saved 1' "$p.log"
if [[ "$kind" == perf ]]; then
    python3 -B Tools/summary.py "$tag"
    python3 -B Tools/stunt_verify.py "$p" --perf
    exit
fi
python3 -B Tools/stunt_verify.py "$p"
[[ "$kind" == movie ]] || exit 0
for ((n=0;n<1860;n++));do printf -v path '%s/%04d.png' "$p" "$n";test -s "$path";done
cat > "$p/chapters.txt" <<'CHAPTERS'
;FFMETADATA1
[CHAPTER]
TIMEBASE=1/60
START=0
END=162
title=飞行设置
[CHAPTER]
TIMEBASE=1/60
START=162
END=333
title=湖上滚转
[CHAPTER]
TIMEBASE=1/60
START=333
END=536
title=倒飞掠过鸟居
[CHAPTER]
TIMEBASE=1/60
START=536
END=762
title=后空翻与手动滚转
[CHAPTER]
TIMEBASE=1/60
START=762
END=1020
title=贴水拔升
[CHAPTER]
TIMEBASE=1/60
START=1020
END=1260
title=撞击老樟树
[CHAPTER]
TIMEBASE=1/60
START=1260
END=1500
title=撞击电线杆
[CHAPTER]
TIMEBASE=1/60
START=1500
END=1674
title=入水
[CHAPTER]
TIMEBASE=1/60
START=1674
END=1860
title=复飞穿门
CHAPTERS
meta="$(cat Content/Flight/RotorCredits.txt)
$(cat Content/Flight/FieldCredits.txt)"
ffmpeg -nostdin -loglevel warning -framerate 60 -i "$p/%04d.png" -f f32le -ar 48000 -ac 2 -i "$p/mixer.f32" \
    -f ffmetadata -i "$p/chapters.txt" -map 0:v:0 -map 1:a:0 -map_chapters 2 \
    -vf "scale=iw:ih:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p" \
    -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 16 -g 60 -bf 3 -threads 6 \
    -af "afade=t=in:st=0:d=0.09,afade=t=out:st=30.37:d=0.63" -c:a aac -b:a 224k -ar 48000 \
    -metadata title="水凪站   /   MINAGI FPV 02.4" -metadata comment="$meta" -movflags +faststart "$p.mp4"
python3 -B Tools/stunt_verify.py "$p" --movie

