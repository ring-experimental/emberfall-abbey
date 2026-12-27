#!/bin/bash
# all tutorial bots side by side: tools/tut.sh [bots…]
cd "$(dirname "$0")/.."; mkdir -p shots; S=shots; for b in ${@:-run fight trust idle pad unit}; do (BOT=$b BASE=${BASE:-http://localhost:5190} timeout 170 node tools/play.mjs tools/tests/tutorial.mjs '?auto&q=perf' 960x540 2>&1 | grep -v "powerPref" > $S/tut_$b.txt) & done; wait; for b in ${@:-run fight trust idle pad unit}; do echo "== $b"; cut -c1-420 $S/tut_$b.txt; done
