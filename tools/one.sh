#!/bin/zsh
# one.sh <test> <label>: runs one test class of EnhancedTests in NyLeve (or MAP), URL = its options; what it tells is printed, its pictures are old/<label>.png
S=${0:A:h:h}; cd $S || exit 1; H=$S/home; A="$H/Library/Application Support/Unreal"; t=$1 l=$2
cp -c built/{EnhancedArt,EnhancedLake,EnhancedLife,EnhancedVortex,UnrealEnhanced,EnhancedTests}.u "$A/System/" || exit 1
mkdir -p "$A/System/Screenshots" old/shots; for f in "$A"/System/Screenshots/*.*(N); do mv $f old/shots/; done
HOME=$H CFFIXED_USER_HOME=$H ./Unreal.app/Contents/MacOS/Unreal "${MAP:-NyLeve}?Mutator=${MODS-UnrealEnhanced.Enhanced,}EnhancedTests.$t$URL" -log -nosound > old/one.log 2>&1 & p=$!
for i in {1..120}; do kill -0 $p 2>/dev/null || break; sleep 0.5; done; kill -0 $p 2>/dev/null && { echo timeout; kill $p; sleep 1; }
grep -a "TRIAL\|rror\|ScriptWarn\|Critical\|ccessed None\|ssertion" "$A/System/Unreal.log" | cut -c1-260 | head -${LINES_MAX:-25}; tail -3 old/one.log | cut -c1-200
f=("$A"/System/Screenshots/*.*(NOm)); [ ${#f} -gt 0 ] && tools/sheet.sh old/$l.png ${COLS:-2} ${WIDE:-900} $f
