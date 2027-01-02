#!/bin/zsh
# all.sh: the whole way from the fork to the two packages. NOEX=1: with what was exported last; KEEP=1: the models themselves are as they were
cd ${0:A:h:h}; [ -n "$NOEX" ] || tools/ex.sh | tail -2; [ -e out/pieces.txt ] || exit 1
python3 tools/mod.py out 6100 -7900 -1100 99999 || exit 1
[ -n "$KEEP" ] || [ ! -e lin/SystemARM64/EnhancedArt.u ] || mv lin/SystemARM64/EnhancedArt.u old/
tools/lake.sh || tools/make.sh; python3 -I tools/imports.py lin/SystemARM64/EnhancedArt.u; ls -la lin/SystemARM64/EnhancedArt.u
