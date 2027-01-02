#!/bin/zsh
# gate.sh <n>...: breaks these walls one after the other, and looks whether shots, rockets and creatures get through (EnhancedTests.TestGate)
S=${0:A:h:h}; cd $S || exit 1; A="$S/home/Library/Application Support/Unreal"; cp -c lin/SystemARM64/{EnhancedArt,EnhancedLake,UnrealEnhanced,EnhancedTests}.u "$A/System/" || exit 1
for n in $@; do
  HOME=$S/home CFFIXED_USER_HOME=$S/home ./Unreal.app/Contents/MacOS/Unreal "NyLeve?Mutator=UnrealEnhanced.Enhanced,EnhancedTests.TestGate?Wall=$n$URL" -log -nosound > gate.log 2>&1 & p=$!
  for i in {1..80}; do kill -0 $p 2>/dev/null || break; sleep 0.5; done; kill -0 $p 2>/dev/null && { echo timeout; kill $p; sleep 1; }
  grep -a "TRIAL\|ENHANCED opened\|rror\|ScriptWarn\|ccessed None" "$A/System/Unreal.log" | cut -c1-180 | head -${LINES_MAX:-40}
done
