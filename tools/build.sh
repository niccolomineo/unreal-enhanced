#!/bin/zsh
# builds; fails loudly so no capture is ever taken from a stale binary
cd ${0:A:h:h}; cd ${ENGINE:-../engine} && cmake --build build -j 10 --target SurrealEngine > build/build.log 2>&1 && exit 0
grep "error" -A4 build/build.log | head -40; exit 1
