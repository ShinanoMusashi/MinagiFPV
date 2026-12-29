#!/bin/bash
# Apply the same frame budget used in the 60 FPS comparison for this run only.
set -eu
cd "$(dirname "$0")"
echo "水凪站    ·    本次试飞以 60 FPS 为上限"
exec ./Start.command "-ExecCmds=t.MaxFPS 60" "$@"
