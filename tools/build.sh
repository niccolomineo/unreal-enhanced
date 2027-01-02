#!/bin/zsh
# build.sh: compiles the exporter, into metal/exporter/
cd ${0:A:h:h}/exporter && mkdir -p ../metal/exporter; f=(*.cpp)
print -l $f | xargs -P 6 -I{} c++ -std=c++20 -O3 -DNDEBUG -Wall -Wno-logical-op-parentheses -c {} -o ../metal/exporter/{}.o && c++ ../metal/exporter/${^f}.o -lz -o ../metal/exporter/exporter
