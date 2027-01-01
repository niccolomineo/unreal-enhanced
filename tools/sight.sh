#!/bin/zsh
# sight.sh <n> [seed]: from n random places: is anything missing that should be in sight? Looks twice from each, once with nothing left out
cd ${0:A:h:h}; P=venv/bin/python; export NOMAKE=1 URL="?Light=-1?Pairs=1"
look() { # label, places
  local l=$1; shift; local v=(0,0,0,0,0 $@); LINES_MAX=99 tools/ev.sh $l $v | grep "timeout\|rror"
  $P -I - $l $@ <<'E'
import sys
from PIL import Image,ImageChops
l,places=sys.argv[1],sys.argv[2:]; bad=[]
for k,v in enumerate(places):
    a,b=[Image.open('%s-%d.png'%(l,2*k+3+j)).convert('L').resize((160,90),Image.BOX) for j in(0,1)]
    p=sum(v>20 for v in ImageChops.difference(a,b).tobytes())
    if p>12: bad.append((p,2*k+3,v))
    if max(a.tobytes())<3: print('black',v)
print(l,len(bad),'of',len(places),'differ:',sorted(bad)[::-1])
E
}
V=($(python3 - $1 ${2:-1} <<'E'
import sys,random
c=open('tools/nav.txt').read().split(); random.seed(int(sys.argv[2])) # where creatures and players go: TRIAL nav of ?Paths=1
for f in random.sample(c,int(sys.argv[1])): print('%s,0,%d'%(f,random.randrange(65536)))
E
)); look ia $V
