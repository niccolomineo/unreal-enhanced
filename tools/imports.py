# imports.py <package.u>: do the models point to the textures they were given? prints the textures a package takes from others
import struct,sys
d=open(sys.argv[1],'rb'); h=d.read(64); tag,ver,flags,nn,no,en,eo,inn,io=struct.unpack('<IiIiiiiii',h[:36])
d.seek(0,2); size=d.tell(); d.seek(no); b=d.read(min(size-no,60_000_000))
def ci(b,p):
    x=b[p]; p+=1; neg=x&128; v=x&63; s=6
    if x&64:
        while True:
            x=b[p]; p+=1; v|=(x&127)<<s; s+=7
            if not x&128: break
    return (-v if neg else v),p
p=0;names=[]
for i in range(nn):
    l,p=ci(b,p); names.append(b[p:p+l-1].decode('latin1')); p+=l+4
d.seek(io); b=d.read(400000); p=0; imp=[]
for i in range(inn):
    a,p=ci(b,p); c,p=ci(b,p); o=struct.unpack('<i',b[p:p+4])[0]; p+=4; n,p=ci(b,p); imp.append((names[c],o,names[n]))
got=set()
for c,o,n in imp:
    if 'exture' in c:
        q=[n]
        while o<0: q.append(imp[-o-1][2]); o=imp[-o-1][1]
        got.add('.'.join(q[::-1]))
want={g.split(',')[0] for l in open('out/pieces.txt') if l.startswith('lod') for g in l.split()[1:] if '.' in g}
have={(g.split('.')[0]+'.'+g.split('.')[-1]).lower() for g in got}
print('not as asked:',sorted(w for w in want if w.lower() not in have)); print('instead:',sorted(g for g in got if (g.split('.')[0]+'.'+g.split('.')[-1]).lower() not in {w.lower() for w in want}))
