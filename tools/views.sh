#!/bin/zsh
# views.sh <label> <columns> <view>...: as ev.sh without compiling, twelve views at a time, with all pictures in old/<label>.png
cd ${0:A:h:h}; l=$1 c=$2; shift 2; f=()
while [ $# -gt 0 ]; do n=$(($#<12?$#:12)); NOMAKE=1 MODS=${MODS-UnrealEnhanced.Enhanced,} tools/ev.sh old/vw ${@[1,$n]} | grep -a "fps\|rror\|STALE\|ccessed\|ENH"; for i in {1..$n}; do [ -e old/vw-$i.png ] && { mv old/vw-$i.png old/$l-$((${#f}+1)).png; f+=old/$l-$((${#f}+1)).png; }; done; shift $n; done
tools/sheet.sh old/$l.png $c ${WIDE:-800} $f
