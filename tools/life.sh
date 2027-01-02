#!/bin/zsh
# life.sh [model...]: makes the finer creatures (tools/life.py) and compiles EnhancedLife
cd ${0:A:h:h}; venv/bin/python tools/life.py $@ || exit 1; for f in EnhancedLife EnhancedTests; do [ -e built/$f.u ] && mv built/$f.u old/; done
tools/ucc.sh make -silent > make.txt; grep -a "rror\|ssertion" make.txt | sort | uniq -c | head -12; ls -la built/EnhancedLife.u
