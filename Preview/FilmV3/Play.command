#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec ./Replay.command --play "$@"
