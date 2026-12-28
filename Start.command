#!/bin/bash
# Native UE 5.9 game, no changes to an editor session already in use.
set -eu
cd "$(dirname "$0")"
export LC_ALL=C
echo "水凪站   /   MINAGI  FPV    ·    UE 5.9"
echo "WASD 移动    鼠标 转向    Space 上升    Ctrl 下降    Shift 加速"
echo "1–5 起飞点    R 复位    H 仪表    F 图传    Tab 帮助    Esc 退出"
echo "正在加载场景和 Metal 着色器，初次启动可能需要几分钟。"
if [ ! -f Binaries/Mac/libUnrealEditor-MinagiFPV.dylib ]; then
    ./Tools/build.sh
fi
mkdir -p Saved
exec ./Tools/ue.sh -game -windowed -ResX=1440 -ResY=810 -ForceRes -WinX=60 -WinY=70 -stdout "$@" > Saved/LastFlight.log 2>&1
