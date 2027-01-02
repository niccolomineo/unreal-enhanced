#!/bin/zsh
# all.sh: the whole way from the fork to the packages. NOEX=1: with what was exported last; KEEP=1: the models themselves are as they were
cd ${0:A:h:h}; [ -n "$NOEX" ] || tools/ex.sh | tail -2; [ -e out/pieces.txt ] || exit 1
venv/bin/python tools/mod.py out 6100 -7900 -1100 99999 || exit 1
[ -n "$KEEP" ] || [ ! -e built/EnhancedArt.u ] || mv built/EnhancedArt.u old/
venv/bin/python tools/enlarge.py && venv/bin/python tools/vortex.py || exit 1; [ -n "$KEEP" ] || [ ! -e built/EnhancedVortex.u ] || mv built/EnhancedVortex.u old/
[ -e src/EnhancedLife/Classes/EnhancedLife.uc ] || venv/bin/python tools/life.py || exit 1
tools/lake.sh || tools/make.sh; python3 -I tools/imports.py built/EnhancedArt.u; ls -la built/EnhancedArt.u
