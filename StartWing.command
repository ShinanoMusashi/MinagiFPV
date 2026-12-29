#!/bin/bash
# Start at the station in follow view. K explicitly saves aircraft and view.
set -eu
cd "$(dirname "$0")"
echo "电动固定翼    ·    站台手掷    /    按 Space 出发，C 切换机头与跟随视角"
echo "先用 A / D 轻压坡度，再轻点 S 拉起做转弯，回程用反向副翼滚平。"
echo "Tab → 飞行 → 机型    教练 / 短距 / 滑翔 / 三角翼    G 切三档襟翼或扰流，K 保存"
echo "使用 Zorro 时按 I 接管，油门先收到底，再推到 56% 投掷。"
exec ./Start60.command -Wing -Normal -Chase "$@"
