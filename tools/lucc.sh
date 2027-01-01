#!/bin/zsh
# lucc.sh <args>: the compiler of OldUnreal (Linux, ARM) in a throw-away container; sources in src/, game in lin/, result in lin/SystemARM64
S=${0:A:h:h}
docker run --rm --platform linux/arm64 -e HOME=/tmp -v $S/lin:/u -v $S/src/EnhancedArt:/u/EnhancedArt -v $S/src/EnhancedLake:/u/EnhancedLake -v $S/src/UnrealEnhanced:/u/UnrealEnhanced -v $S/src/EnhancedTests:/u/EnhancedTests -w /u/SystemARM64 ue-ucc-arm ./ucc-bin-arm64 "$@" -nohomedir 2>&1 | tr '\r' '\n' | grep -av "^ *$\|GetOuter()->IsIn"
