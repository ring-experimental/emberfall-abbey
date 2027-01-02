#!/bin/sh
# sh unreal/tools/prop_out.sh <list.json>      see prop_out.py
R=$(cd "$(dirname "$0")/.." && pwd -W)
"/d/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$R/Emberfall/Emberfall.uproject" -EnablePlugins=GLTFExporter -run=pythonscript -script="$R/tools/prop_out.py $1" -unattended -nosplash -AllowCommandletRendering -stdout -FullStdOutLogOutput
