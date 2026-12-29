#!/bin/bash
# A one-off practice session. Existing settings are kept until you press K.
set -eu
cd "$(dirname "$0")"
echo "特技飞行    ·    站台地面    /    按住 Space 起飞，L 到湖上练习"
exec ./Start60.command -SportPractice "$@"

