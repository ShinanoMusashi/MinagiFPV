#!/bin/bash
# Open the radio desk on the platform. Merely connecting never arms the simulation.
set -eu
cd "$(dirname "$0")"
echo "水凪站    ·    美国手 Mode 2    /    站台地面校准"
echo "I 遥控器设置   Tab 继续   P 柔和 / 全速角速率   U 原版键鼠   R 复飞"
echo "Zorro 接上后选 USB Joystick。确认四轴后切换「飞行输入」，或选「摇杆校准」。"
echo "校准时油门放到底。Enter 应用，K 保存。Normal / Sports 默认从最低位给油，其他轴回中。解锁后慢推起飞，HOVER 为参考悬停量。"
echo "默认右杆回中保持倾角，反打回正。要自动回平可在「通道映射 → 穿越机 Normal」另选自稳。"
echo "Tab → 飞行 → 机型可选四种固定翼。F2 切回上次的机型。油门归零后推到 56% 投掷，C 切换视角。"
echo "短距襟翼 / 滑翔扰流用 G 切换。可在通道映射里自选一个空闲三档通道。"
echo "CH5 加速    CH7 高位 Sports    CH8 高位复飞    菜单中可重新绑定。"
echo "还没有设备时，可选「开启键盘试杆」。"
exec ./Start60.command -Quad -RadioDesk "$@"
