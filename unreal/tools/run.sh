#!/bin/sh
# plays the project without a window on the screen:  sh unreal/tools/run.sh -EmTour | -EmBot [-EmEvery=5]   pictures: Saved/Shots, log: Export/run.txt
# OUT=name keeps pictures (Saved/Shots/name) and log (Export/run_name.txt) of this run apart, so that two can go at once
R=$(cd "$(dirname "$0")/.." && pwd -W); D="$R/Emberfall/Saved/Shots${OUT:+/$OUT}"; mkdir -p "$D"; rm -f "$D/"*.png; T="$R/Export/run${OUT:+_$OUT}.txt"
MSYS2_ARG_CONV_EXCL="/Game" timeout ${LIMIT:-110} "/d/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$R/Emberfall/Emberfall.uproject" /Game/Emberfall/Maps/${MAP:-Abbey} -game -windowed -ResX=${W:-1600} -ResY=${H:-900} -RenderOffscreen -nosplash -ExecCmds="DisableAllScreenMessages" -unattended -stdout -FullStdOutLogOutput ${OUT:+-EmShots=$OUT} "$@" > "$T" 2>&1
echo "exit $?"; grep -E "EMBER|Fatal|Assertion|Ensure|error X|LogScript: Error" "$T" | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-300 | tail -${N:-40}
