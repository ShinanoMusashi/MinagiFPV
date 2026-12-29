#!/bin/bash
# Native UE 5.9 game, no changes to an editor session already in use.
set -eu
cd "$(dirname "$0")"
export LC_ALL=C
echo "水凪站   /   MINAGI  FPV 02.6    ·    UE 5.9"
echo "已停在站台路面。按住 Space 起飞，Home 回到起点。"
echo "Y 晴 / 雨 / 雪    O 早晨 / 黄昏 / 夜晚    Tab → 天气 可直接选九种组合，K 保存"
echo "WASD 移动    鼠标 转向    Space 上升    Ctrl 下降    Shift 加速"
echo "Tab / Esc 飞行设置    P 切换 Normal / Sports    L 湖上练习    R 复飞"
echo "键鼠 Sports    Q / E 左右滚转    Z 整圈    X 倒飞    G 后空翻    C 回正    Shift + Space 拔升"
echo "I 遥控器与校准    U 交还键鼠    P 自稳 / Acro    菜单内 Z / X 切换子页"
echo "1–5 起飞点    6 轨旁草带    7 水上悬停    8 老樟树    9 寺前林道"
echo "V 电机声 -/+    N 环境声 [/]    B 配乐 ,/.    0 全部静音或恢复"
echo "J 气流    T 电机仪表    H 仪表    F 图传    退出请打开菜单后点「退出游戏」并确认"
echo "正在加载场景和 Metal 着色器，初次启动可能需要几分钟。"
if [ ! -f Binaries/Mac/libUnrealEditor-MinagiFPV.dylib ]; then
    ./Tools/build.sh
fi
mkdir -p Saved
exec ./Tools/ue.sh -game -windowed -ResX=1440 -ResY=810 -ForceRes -WinX=60 -WinY=70 -stdout "$@" > Saved/LastFlight.log 2>&1
