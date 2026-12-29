#!/bin/bash
# Open the radio desk on the platform. Merely connecting never arms the simulation.
set -eu
cd "$(dirname "$0")"
echo "水凪站    ·    美国手 Mode 2    /    站台地面校准"
echo "I 遥控器设置   Tab 继续   P 自稳 / Acro   U 原版键鼠   R 复飞"
echo "Zorro 接上后选 USB Joystick。确认四轴后切换「飞行输入」，或选「摇杆校准」。"
echo "校准时油门放到底。Enter 应用，K 保存。Normal 先回中，Sports 先收到底。待油门解锁后，按屏幕提示推高起飞。"
echo "CH5 加速    CH7 高位 Sports    CH8 高位复飞    菜单中可重新绑定。"
echo "还没有设备时，可选「开启键盘试杆」。"
exec ./Start60.command -RadioDesk "$@"
