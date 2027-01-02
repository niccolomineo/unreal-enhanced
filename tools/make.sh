#!/bin/zsh
# make.sh: compiles the scripts again; the models only if EnhancedArt.u, EnhancedLake.u or EnhancedLife.u is missing
cd ${0:A:h:h}; for f in UnrealEnhanced EnhancedTests; do [ -e built/$f.u ] && mv built/$f.u old/; done
tools/ucc.sh make -silent > make.txt; grep -a "arning\|rror" make.txt | sort -u | head -12; ls built/{UnrealEnhanced,EnhancedTests}.u
