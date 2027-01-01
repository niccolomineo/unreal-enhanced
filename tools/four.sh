#!/bin/zsh
# four.sh <label> <n>: the first n pictures of a run in one, two abreast
S=${0:A:h:h}; cd $S; in=(); f=""; l=""; s=""
for i in {1..$2}; do in+=(-i $1-$i.png); f+="[$((i-1))]scale=1000:-1[s$i];"; s+="[s$i]"; l+="$(( ((i-1)%2)*1000 ))_$(( ((i-1)/2)*563 ))|"; done
ffmpeg -v error -y $in -filter_complex "$f${s}xstack=inputs=${2}:layout=${l%|}:fill=black" $1.png
