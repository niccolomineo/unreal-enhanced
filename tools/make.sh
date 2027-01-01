#!/bin/zsh
# make.sh: compiles the scripts again; the models only if EnhancedArt.u or EnhancedLake.u is missing
cd ${0:A:h:h}; for f in UnrealEnhanced EnhancedTests; do [ -e lin/SystemARM64/$f.u ] && mv lin/SystemARM64/$f.u old/; done
tools/lucc.sh make -silent > make.txt; grep -a "arning\|rror" make.txt | sort -u | head -12; ls lin/SystemARM64/{UnrealEnhanced,EnhancedTests}.u
