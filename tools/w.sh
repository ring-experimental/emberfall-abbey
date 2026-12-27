#!/bin/bash
# quick world captures: tools/w.sh name "query" [name "query"...] ; size via WH
SP="shots"; a=(); while [ $# -gt 0 ]; do a+=("$SP/$1.jpg|${PG:-/lab/world.html}?$2|${WH:-1600x900}|$JS"); shift 2; done
node tools/shot.mjs "${a[@]}" | grep -a . | grep -av "vite\]\|powerPref\|status of 404\|^l \[w\] [^t]" | cut -c1-${CUT:-300} | head -${N:-30}
