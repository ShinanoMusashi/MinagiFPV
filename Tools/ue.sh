#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
UE="${MINAGI_UE_ROOT:-/Users/Shared/Epic Games/UE_5.9/Engine}"
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
export PATH="$(dirname "$(xcrun --sdk macosx --find metal)"):$PATH"
exec "$UE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/MinagiFPV.uproject" "$@" -NoSplash -NoSound -NoLiveCoding -NoAutoRecompile -NoSourceControl -NoP4 -NoVSync -NoScreenMessages -NoSteam -NoAnalytics -NoSendAnalytics -NoCrashDialog "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"
