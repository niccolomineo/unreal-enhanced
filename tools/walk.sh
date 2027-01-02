#!/bin/zsh
# walk.sh [x,y,z>x,y]...: walks somebody along these ways in the real game and says where they end (EnhancedTests.TestWalk). Without any: into the huts, up to the lofts, the granaries and the lookout
S=${0:A:h:h}; cd $S || exit 1; A="$S/home/Library/Application Support/Unreal"; cp -c built/{EnhancedArt,EnhancedLake,UnrealEnhanced,EnhancedTests}.u "$A/System/" || exit 1
W=($@); [ ${#W} = 0 ] && W=('2500,-12226,-5697>2660,-12220' '6733,-8434,-1185>6672,-8549' '1706,-12984,-5710>1560,-13120' '2074,-13055,-5710>2030,-13250' '5748,-8491,-1200>5560,-8560' '5621,-7959,-1200>5430,-7900' '2230,-11878,-5710>2230,-11700' '5900,-8674,-1200>5900,-8850' '5679,-7790,-1200>5560,-7640' '1414,-13256,-5710>1560,-13120')
HOME=$S/home CFFIXED_USER_HOME=$S/home ./Unreal.app/Contents/MacOS/Unreal "NyLeve?Mutator=UnrealEnhanced.Enhanced,EnhancedTests.TestWalk?Ways=${(j:_:)W}$URL" -log -nosound > walk.log 2>&1 & p=$!
for i in {1..180}; do kill -0 $p 2>/dev/null || break; sleep 0.5; done; kill -0 $p 2>/dev/null && { echo timeout; kill $p; sleep 1; }
grep -a "TRIAL\|ENHANCED opened\|rror\|ScriptWarn\|ccessed None" "$A/System/Unreal.log" | cut -c1-200 | head -${LINES_MAX:-60}
