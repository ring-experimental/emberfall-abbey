#!/bin/sh
# the game without the editor -> unreal/Dist/<Shipping|Development>/Windows:  sh unreal/tools/package.sh [Shipping|Development] [nocook]     log: Export/package_<config>.txt
# run tools/nanite_flags.py first (ue.sh) when materials were made anew
C=${1:-Shipping}; R=$(cd "$(dirname "$0")/.." && pwd -W); T="$R/Export/package_$C.txt"; [ "$2" = nocook ] && K=-skipcook || K=-cook
MSYS2_ARG_CONV_EXCL="*" "/d/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun -project="$R/Emberfall/Emberfall.uproject" -noP4 -utf8output -unattended -platform=Win64 -clientconfig=$C -build $K -stage -pak -iostore -compressed -prereqs -package $([ $C = Shipping ] && echo -nodebuginfo) -archive -archivedirectory="$R/Dist/$C" > "$T" 2>&1
E=$?; [ $C = Shipping ] && rm -f "$R/Dist/$C/Windows/Emberfall/Binaries/Win64/"*.pdb # one left by an earlier run is not taken away by the archive step
echo "exit $E"; grep -E "error|Error:|BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting|Success - |Failure - " "$T" | sort -u | cut -c1-300 | tail -${N:-25}
