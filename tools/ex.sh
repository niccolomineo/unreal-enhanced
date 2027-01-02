#!/bin/zsh
# ex.sh: writes NyLeve's models again, into out/
cd ${0:A:h:h} && tools/build.sh || exit 1
mkdir -p old; [ -e out ] && mv out old/out-$(date +%s); mkdir -p out/Models out/Textures
venv/bin/python tools/world.py ${GAME:-../game} ${GAME:-../game}/Maps/NyLeve.unr metal/exporter/level && metal/exporter/exporter metal/exporter/level out > ex.log 2>&1; grep "^Export" ex.log
