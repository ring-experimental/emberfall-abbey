#!/bin/sh
# starts the editor (window stays off the screen) with Epic's Fab toolset on for this run only and lets tools/fab.py make the calls of Export/fab/calls.json
R=$(cd "$(dirname "$0")/.." && pwd -W); rm -f "$R/Export/fab/answers.json"
mkdir -p "$R/Export/fab/config"; cp "$R"/Emberfall/Config/*.ini "$R/Export/fab/config/" # an editor with a window writes its own defaults into these: put back afterwards
timeout ${LIMIT:-150} "/d/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$R/Emberfall/Emberfall.uproject" -EnablePlugins=ToolsetRegistry -RenderOffscreen -nosplash -NoSound -log "-abslog=$R/Export/fab/log.txt" "-ExecCmds=py $R/tools/fab.py"
E=$?; cp "$R"/Export/fab/config/*.ini "$R/Emberfall/Config/"; echo exit $E; cat "$R/Export/fab/answers.json"
