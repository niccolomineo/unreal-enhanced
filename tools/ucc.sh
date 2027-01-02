#!/bin/zsh
# ucc.sh <args>: the compiler that comes with the Mac game, in a home of its own (uc/): sources in src/, the game's files in home/, result in built/
S=${0:A:h:h}; U="$S/uc/Library/Application Support/Unreal"; G="$S/home/Library/Application Support/Unreal"
if [ ! -e "$U/System/UnrealOSX.ini" ]; then
  mkdir -p "$U/System"; for p in EnhancedArt EnhancedLake EnhancedLife EnhancedVortex UnrealEnhanced EnhancedTests; do ln -sfn $S/src/$p "$U/$p"; done; for d in Maps Music Sounds Textures; do ln -sfn "$G/$d" "$U/$d"; done; ln -sfn "$U/System" $S/built
  grep -av "EditPackages=.*Enhanced" "$G/System/UnrealOSX.ini" | awk '{print} /EditPackages=UDSDemo/{n = split("EnhancedArt EnhancedLake EnhancedLife EnhancedVortex UnrealEnhanced EnhancedTests", p, " "); for (k = 1; k <= n; k++) print "EditPackages=" p[k]}' > "$U/System/UnrealOSX.ini"; cp "$G/System/User.ini" "$U/System/"
fi
HOME=$S/uc CFFIXED_USER_HOME=$S/uc $S/Unreal.app/Contents/MacOS/UCC "$@" 2>&1 | tr '\r' '\n' | grep -av "^ *$\|GetOuter()->IsIn\|; \(Pars\|Compil\)ing"
