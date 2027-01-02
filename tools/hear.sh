#!/bin/zsh
# hear.sh <test> <out.wav>: as one.sh, and what one would hear goes into a file instead of the speakers
S=${0:A:h:h}; cd $S || exit 1; H=$S/home; A="$H/Library/Application Support/Unreal"; c=$S/old/hear.conf; w=${2:A}
print "[general]\ndrivers=wave\nchannels=stereo\n[wave]\nfile=$w" > $c
cp -c built/{EnhancedArt,EnhancedLake,EnhancedLife,EnhancedVortex,UnrealEnhanced,EnhancedTests}.u "$A/System/" || exit 1
ALSOFT_CONF=$c ALSOFT_DRIVERS=wave HOME=$H CFFIXED_USER_HOME=$H ./Unreal.app/Contents/MacOS/Unreal "${MAP:-NyLeve}?Mutator=${MODS-UnrealEnhanced.Enhanced,}EnhancedTests.$1$URL" -log > old/hear.log 2>&1 & p=$!
for i in {1..${LONG:-120}}; do kill -0 $p 2>/dev/null || break; sleep 0.5; done; kill -0 $p 2>/dev/null && { echo timeout; kill $p; }
grep -a "TRIAL\|ALAudio\|rror\|ccessed None" "$A/System/Unreal.log" | cut -c1-200 | head -${LINES_MAX:-40}; ls -la $w
