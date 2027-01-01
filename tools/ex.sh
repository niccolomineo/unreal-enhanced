#!/bin/zsh
# ex.sh: writes NyLeve's models again, into out/
S=${0:A:h:h}; cd $S || exit 1; $S/tools/build.sh || exit 1
mv out old/out-$(date +%s); mkdir -p out/Models out/Textures
${ENGINE:-../engine}/build/SurrealEngine.app/Contents/MacOS/SurrealEngine --url=NyLeve --export=$S/out --shot=$S/ex.png --shotframe=2 ${=EXOPTS} ${GAME:-../game} -ApplePersistenceIgnoreState YES > ex.log 2>&1; grep -a "^Export\|rror:" ex.log | cut -c1-200
