#!/bin/sh
# runs a Python file inside the Unreal editor without a window:  sh unreal/tools/ue.sh unreal/tools/xyz.py [args]
R=$(cd "$(dirname "$0")/../.." && pwd -W); S="$R/$1"; shift
"/d/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$R/unreal/Emberfall/Emberfall.uproject" -run=pythonscript -script="$S $*" -unattended -nosplash ${RHI--AllowCommandletRendering} -stdout -FullStdOutLogOutput
