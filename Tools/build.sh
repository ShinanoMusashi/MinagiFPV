#!/bin/bash
set -eu
export LC_ALL=C
cd "$(dirname "$0")/.."
UE="${MINAGI_UE_ROOT:-/Users/Shared/Epic Games/UE_5.9/Engine}"
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
exec "$UE/Build/BatchFiles/Mac/Build.sh" MinagiFPVEditor Mac Development -Project="$PWD/MinagiFPV.uproject" -NoHotReloadFromIDE -WaitMutex -MaxParallelActions=6
