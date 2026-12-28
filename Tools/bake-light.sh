#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
E="${MINAGI_UE_ROOT:-/Users/Shared/Epic Games/UE_5.9/Engine}/Source/ThirdParty/Intel/Embree/Deploy/embree-4.3.3/include"
B="/Applications/Blender.app/Contents/Resources/lib"
mkdir -p Bake/cxx-cache
xcrun clang++ -O3 -std=c++17 -fmodules-cache-path="$PWD/Bake/cxx-cache" -I"$E" Tools/irradiance.cpp -L"$B" -lembree4 -Wl,-rpath,"$B" -o Bake/Irradiance
./Bake/Irradiance "${1:-21}" "${2:-8}"
mv Bake/Light.tmp Bake/LightMesh.sun
"${MINAGI_PY:-/Applications/Blender.app/Contents/Resources/5.3/python/bin/python3.13}" -B Tools/realtime.py
