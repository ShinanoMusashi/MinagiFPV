#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
UE="${MINAGI_UE_ROOT:-/Users/Shared/Epic Games/UE_5.9/Engine}"
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
export PATH="$(dirname "$(xcrun --sdk macosx --find metal)"):$PATH"
# Normal play uses the mixer. Keep historical automated captures quiet.
case " $* " in
  *" -MinagiMeter "*) ;;
  *" -FleetCheck "*|*" -FleetCapture "*|*" -FlightCheck "*|*" -FlightCapture "*|*" -RadioCheck "*|*" -RadioFilm "*|*" -RadioHardware "*|*" -RadioTiming "*|*" -MinagiTrials "*|*" -MinagiStuntFilm "*|*" -MinagiStuntPreview "*|*" -MinagiStuntPerf "*|*" -MinagiFilm "*|*" -MinagiCheck "*|*" -MinagiTour "*|*" -MinagiViews "*|*" -MinagiProfile "*|*" -run="*) set -- "$@" -NoSound ;;
esac
exec "$UE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/MinagiFPV.uproject" "$@" -NoSplash -NoLiveCoding -NoAutoRecompile -NoSourceControl -NoP4 -NoVSync -NoScreenMessages -NoSteam -NoAnalytics -NoSendAnalytics -NoCrashDialog "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"
