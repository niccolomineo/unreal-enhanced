#!/bin/zsh
# lake.sh: the lakes and falls again, from what exw.sh and env.sh wrote
cd ${0:A:h:h}; venv/bin/python tools/water.py || exit 1; [ -e built/EnhancedLake.u ] && mv built/EnhancedLake.u old/; tools/make.sh
