#!/bin/sh
# compiles the game's C++ and prints only what matters
"/d/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" ${1:-EmberfallEditor} Win64 Development -Project="$(cd "$(dirname "$0")/../Emberfall" && pwd -W)/Emberfall.uproject" -WaitMutex 2>&1 | grep -E "error|Error|warning C|Result|Total" | sort -u | sed 's/.*Source.Emberfall.//' | cut -c1-260 | head -${2:-40} | tee "$(dirname "$0")/../Export/build.txt"; ! grep -q Failed "$(dirname "$0")/../Export/build.txt"
