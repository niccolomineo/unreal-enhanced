#!/bin/zsh
# exw.sh: only what the exporter knows of the water, into out/ (half a minute)
cd ${0:A:h:h}; tools/build.sh || exit 1
${ENGINE:-../engine}/build/SurrealEngine.app/Contents/MacOS/SurrealEngine --url=NyLeve --what=water --export=$PWD/out --shot=$PWD/ex.png --shotframe=2 ${GAME:-../game} -ApplePersistenceIgnoreState YES > exw.log 2>&1; grep -a "^Export\|rror:" exw.log | cut -c1-200; ls -la out/lake*.txt out/water.txt
