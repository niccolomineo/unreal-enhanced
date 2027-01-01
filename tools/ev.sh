#!/bin/zsh
# ev.sh <label> <view>...: compiles the mod (unless NOMAKE=1), looks at it in the real game on the Mac; views are x,y,z,pitch,yaw; the picture is <label>.png. URL = more options, MODS = other mutators; AT=2 = in a copy of the home, so that several can run at once: for what they write down only, since a window behind another gives old pictures and its speed means nothing
S=${0:A:h:h}; cd $S || exit 1; l=$1; shift; for f in $l-<->.png(N); do mv $f old/shots/${f:t}; done
[ -n "$AT" ] && { [ -d old/home$AT ] || cp -cR home old/home$AT; }; H=$S/${AT:+old/}home$AT; A="$H/Library/Application Support/Unreal"
if [ -z "$NOMAKE" ]; then for f in UnrealEnhanced EnhancedTests; do [ -e lin/SystemARM64/$f.u ] && mv lin/SystemARM64/$f.u old/; done; tools/lucc.sh make -silent > make.txt; grep -a "Warning\|Error\|rror,\|find file" make.txt; fi
cp -c lin/SystemARM64/{EnhancedArt,EnhancedLake,UnrealEnhanced,EnhancedTests}.u "$A/System/" || exit 1
mkdir -p "$A/System/Screenshots" old/shots; for f in "$A"/System/Screenshots/*.*(N); do mv $f old/shots/; done
caffeinate -du -t 90 > /dev/null 2>&1 & HOME=$H CFFIXED_USER_HOME=$H ./Unreal.app/Contents/MacOS/Unreal "${MAP:-NyLeve}?Mutator=${MODS-UnrealEnhanced.Enhanced,EnhancedTests.TestLab,EnhancedTests.TestFight,}EnhancedTests.TestViews?Views=${(j:_:)@}$URL" -log -nosound > $l.log 2>&1 & p=$!
for i in {1..100}; do kill -0 $p 2>/dev/null || break; sleep 0.5; done; kill -0 $p 2>/dev/null && { echo timeout; kill $p; sleep 1; kill -9 $p 2>/dev/null; }
grep -a "TRIAL\|ENHANCED\|rror\|ScriptWarn\|Critical\|ccessed None" "$A/System/Unreal.log" | cut -c1-220 | head -${LINES_MAX:-25}
n=1; was=; for f in "$A"/System/Screenshots/*.*(NOm); do m=$(md5 -q $f); [ "$m" = "$was" ] && echo "STALE $n"; was=$m; cp $f $l-$n.${f:e}; n=$((n+1)); done; ls $l-*.* 2>/dev/null | head
