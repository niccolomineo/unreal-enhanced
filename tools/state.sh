#!/bin/zsh
# state.sh <map> <how the trial gets there from NyLeve: map, or -map without the mod>: does every texture of the game look to the engine as it does when one goes there straight?
cd ${0:A:h:h}; A="${AT:+old/}home$AT/Library/Application Support/Unreal/System/Unreal.log"; export NOMAKE=1 LINES_MAX=12
grab() { tr -d '\r' < "$A" | grep -a "STATE " | sed 's/.*STATE //' | sort -u > $1; }
[ -s st-$1$3.txt ] || { MODS=$3 MAP=$1 URL="?Next=State" tools/ev.sh s1$AT 0,0,0,0,0 0,0,0,0,0 | grep "rror"; grab st-$1$3.txt; }
URL="?Next=$2" tools/ev.sh s2$AT 0,0,0,0,0 | grep "rror\|ENH\|loaded"; grab st-after.txt
python3 -I - st-$1$3.txt <<'P'
import sys
def load(f): return {l.split()[0]:l.split()[1:] for l in open(f,errors='replace') if len(l.split())>=4}
a,b=load(sys.argv[1]),load('st-after.txt'); both=set(a)&set(b); bad=[(k,a[k],b[k]) for k in both if a[k]!=b[k]]
print(sys.argv[1],len(a),len(b),'in common',len(both),'different',len(bad),bad[:6],'still touched',len([k for k in b if 'UnrealEnhanced' in ' '.join(b[k]) or b[k][0]=='True']),'against',len([k for k in a if a[k][0]=='True']))
P
