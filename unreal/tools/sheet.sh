#!/bin/sh
# contact sheet of Saved/Shots:  sh unreal/tools/sheet.sh out.jpg cols name...
cd "$(dirname "$0")/../Emberfall/Saved/Shots"; O=$1; C=$2; shift 2; [ $# = 0 ] && set -- $(ls *.png | sed 's/.png//'); I=""; n=0; for f in "$@"; do I="$I -i $f.png"; n=$((n+1)); done
F=""; for i in $(seq 0 $((n-1))); do F="$F[$i:v]scale=${SW:-960}:-2,setsar=1[v$i];"; done; L=""; for i in $(seq 0 $((n-1))); do L="${L}[v$i]"; done
P=""; for i in $(seq 0 $((n-1))); do c=$((i%C)); r=$((i/C)); X=0; Y=0; [ $c -gt 0 ] && X=$(for k in $(seq 1 $c); do printf "w0+"; done | sed 's/+$//'); [ $r -gt 0 ] && Y=$(for k in $(seq 1 $r); do printf "h0+"; done | sed 's/+$//'); P="$P${P:+|}${X}_${Y}"; done
[ $n = 1 ] && ffmpeg -v error -y $I -vf scale=${SW:-1600}:-2 -q:v 3 "$O" || ffmpeg -v error -y $I -filter_complex "$F${L}xstack=inputs=$n:layout=$P:fill=black" -frames:v 1 -q:v 3 "$O"
