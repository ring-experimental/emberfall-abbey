#!/bin/sh
# plays the project without a window on the screen:  sh unreal/tools/run.sh -EmTour | -EmBot [-EmEvery=5]   pictures: Saved/Shots, log: Export/run.txt
R=$(cd "$(dirname "$0")/.." && pwd -W); rm -f "$R/Emberfall/Saved/Shots/"*.png
MSYS2_ARG_CONV_EXCL="/Game" timeout ${LIMIT:-110} "/d/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$R/Emberfall/Emberfall.uproject" /Game/Emberfall/Maps/${MAP:-Abbey} -game -windowed -ResX=${W:-1600} -ResY=${H:-900} -RenderOffscreen -nosplash -ExecCmds="DisableAllScreenMessages" -unattended -stdout -FullStdOutLogOutput "$@" > "$R/Export/run.txt" 2>&1
echo "exit $?"; grep -E "EMBER|Fatal|Assertion|Ensure|error X|LogScript: Error" "$R/Export/run.txt" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-300 | tail -${N:-40}
