#!/bin/zsh
# package.sh: puts what a player needs into dist/UnrealEnhanced.zip
S=${0:A:h:h}; cd $S || exit 1; mkdir -p dist/System; cp -c built/{EnhancedArt,EnhancedLake,EnhancedLife,EnhancedVortex,UnrealEnhanced}.u src/UnrealEnhanced/UnrealEnhanced.int dist/System/ || exit 1
[ -e dist/UnrealEnhanced.zip ] && mv dist/UnrealEnhanced.zip old/; cd dist && zip -q -r UnrealEnhanced.zip System && ls -lh UnrealEnhanced.zip
