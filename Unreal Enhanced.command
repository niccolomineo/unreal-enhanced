#!/bin/zsh
# Starts NyLeve's Falls with the mod, in OldUnreal's own engine. Keeps its settings and saved games in this folder (home/), apart from any other copy of the game
cd ${0:A:h}; A="$PWD/home/Library/Application Support/Unreal"
cp -c lin/SystemARM64/{EnhancedArt,EnhancedLake,UnrealEnhanced}.u src/UnrealEnhanced/UnrealEnhanced.int "$A/System/"
HOME="$PWD/home" CFFIXED_USER_HOME="$PWD/home" exec ./Unreal.app/Contents/MacOS/Unreal "NyLeve?Mutator=UnrealEnhanced.Enhanced" -log > play.log 2>&1
