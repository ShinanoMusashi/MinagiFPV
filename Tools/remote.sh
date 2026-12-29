#!/bin/bash
# remote.sh [seconds]  live readout from the controller
# remote.sh test       checks without a controller
# remote.sh 10 --samples   read 1000 raw snapshots as CSV (not a USB polling-rate measurement)
set -eu
cd "$(dirname "$0")"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
NAME=remote_probe
if [ "${1:-}" = test ]; then NAME=remote_test; shift; fi
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -Wshadow "$NAME.cpp" -framework IOKit -framework CoreFoundation -o "$OUT/$NAME"
"$OUT/$NAME" "$@"
