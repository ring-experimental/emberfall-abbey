#!/bin/bash
# full world rebuild: level -> export (parallel) -> pack -> layout -> collision/nav
cd "D:/fable-effect/maximum-quality"; B="/c/Program Files/Blender Foundation/Blender 5.2/blender.exe"
[ "$1" = "skip" ] || "$B" -b --factory-startup --python blender/level.py 2>&1 | grep -aE "^SKINS|^OPENING|^LEVEL|^ALPH|^OLAV|Error|line "
IFS="|" read -ra GR <<< "${ONLY:-riev|clois olav bally|alphage shell roof}"; for g in "${GR[@]}"; do "$B" -b blender/out/level.blend --factory-startup --python blender/export.py -- $g 2>&1 | grep -aE "^EXP|Error|line " & done; wait
node --max-old-space-size=16000 tools/mend.mjs | grep "glb"; node tools/pack-world.mjs 2>&1 | grep collision; node tools/layout.mjs | grep cliffs; node tools/floats.mjs --fix | tail -1; node tools/collide.mjs
node tools/lods.mjs riev clois alphage olav bally shell mend mendrock | tail -1
