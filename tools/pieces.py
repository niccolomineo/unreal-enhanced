# pieces.py [out]: triangles of every kind of model at each level of detail, and the heaviest from afar
import sys,collections
o=sys.argv[1] if len(sys.argv)>1 else 'out'; P={}
for l in open(o+'/pieces.txt'):
    f=l.split()
    if f[0]=='piece': cur=f[1];P[cur]=0
    elif f[0]=='lod': P[cur]+=1
tot=collections.defaultdict(lambda:[0]*4); big=[]
for n,l in P.items():
    if n[:4]=='Part':continue
    c=[open('%s/Models/%s%s.obj'%(o,n,'abc'[k])).read().count('\nf ') for k in range(l)]; t=tot[n[:4]+str(l)]; t[0]+=1
    for k in range(l):t[1+k]+=c[k]
    big.append((c[-1],n,c))
for k,v in sorted(tot.items()):print(k,v)
print(*sorted(big)[:-16:-1])
