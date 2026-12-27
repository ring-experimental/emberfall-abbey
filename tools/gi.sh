#!/bin/bash
cd "D:/fable-effect/maximum-quality"; B="/c/Program Files/Blender Foundation/Blender 5.2/blender.exe"
for v in "clois ${1:-400}" "abbey ${1:-400}" "world ${1:-300}"; do "$B" -b blender/out/level.blend --factory-startup --python blender/gibake.py -- $v 2>&1 | grep -aE "DONE|Error|error|line "; done
node -e "const fs=require('fs');const W='public/assets/world/';fs.writeFileSync(W+'gi.json',JSON.stringify({vols:['clois','abbey','world'].map(n=>JSON.parse(fs.readFileSync(W+'gi_'+n+'.json')))}))"
