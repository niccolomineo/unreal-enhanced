#!/bin/zsh
# retry.sh <label> <view>...: ev.sh, again (up to 4 times) while a picture comes out black: the window was covered
cd ${0:A:h:h}; export NOMAKE=1
for t in 1 2 3 4; do rm -f $1-*.png(N); tools/ev.sh "$@" > $1.txt; b=($1-<->.png(NL-60000)); [ ${#b} = 0 ] && break; echo "black: $b"; sleep 3; done
grep "fps\|lab\|rror\|ccessed\|guest\|barrels\|solid\|solid" $1.txt
