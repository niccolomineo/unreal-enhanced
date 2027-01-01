#!/bin/zsh
# sheet.sh <out.png> <columns> <width of each> <pictures>...: pictures side by side
exec ${0:A:h:h}/venv/bin/python -I - "$@" <<'P'
import sys
from PIL import Image
out,n,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); im=[Image.open(f).convert('RGB') for f in sys.argv[4:]]
im=[i.resize((w,i.height*w//i.width)) for i in im]; h=im[0].height
s=Image.new('RGB',(w*min(n,len(im)),h*((len(im)+n-1)//n)))
for k,i in enumerate(im): s.paste(i,(k%n*w,k//n*h))
s.save(out)
P
