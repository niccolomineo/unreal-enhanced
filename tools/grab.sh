#!/bin/zsh
# grab.sh <1|2|3|All|Dust|Save> [picture label]: takes, carries and throws our things (1), the game's own (2), bodies (3), or lets go of every thing at once (All), breaks some (Dust), saves and loads while carrying (Save) (EnhancedTests.TestGrab). AT=2: in a copy of the home, to run several at once (no pictures then)
S=${0:A:h:h}; cd $S || exit 1
[ -n "$AT" ] && { [ -d old/home$AT ] || cp -cR home old/home$AT; }; H=$S/${AT:+old/}home$AT; A="$H/Library/Application Support/Unreal"; L=$S/old/grab-$1.log
cp -c built/{EnhancedArt,EnhancedLake,EnhancedLife,EnhancedVortex,UnrealEnhanced,EnhancedTests}.u "$A/System/" || exit 1
mkdir -p "$A/System/Screenshots" old/shots; for f in "$A"/System/Screenshots/*.*(N); do mv $f old/shots/; done
HOME=$H CFFIXED_USER_HOME=$H ./Unreal.app/Contents/MacOS/Unreal "${MAP:-NyLeve}?Mutator=UnrealEnhanced.Enhanced,EnhancedTests.TestGrab?Grab=$1${2:+?Pics=1}$URL" -log -nosound > $L 2>&1 & p=$!
for i in {1..${WAIT:-150}}; do kill -0 $p 2>/dev/null || break; sleep 0.5; done; kill -0 $p 2>/dev/null && { echo timeout; kill $p; sleep 1; }
grep -a "TRIAL\|ENHANCED took\|ENHANCED broke\|rror\|ScriptWarn\|ccessed None" "$A/System/Unreal.log" | cut -c1-230 | head -${LINES_MAX:-70}
[ -n "$2" ] && { for f in old/$2-<->.*(N); do mv $f old/shots/; done }; n=1; [ -n "$2" ] && for f in "$A"/System/Screenshots/*.*(NOm); do cp $f old/$2-$n.${f:e}; n=$((n+1)); done; true
