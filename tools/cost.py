# cost.py x,y,z,pitch,yaw ...: what the engine has to draw from there: triangles by kind and level of detail, and the dearest models
import sys,math,os,re,collections
near={'Plan':.75,'Leaf':.75,'Card':.75,'Rock':.75}
P=[];cur=None
for l in open('out/pieces.txt'):
    f=l.split()
    if f[0]=='piece': cur=[f[1],tuple(map(float,f[2:5])),tuple(map(float,f[5:7])),0];P.append(cur)
    elif f[0]=='lod': cur[3]+=1
P=[p for p in P if p[0][:4]!='Part']
names=[];grid=None;cells={}
for l in open('out/seen.txt'):
    f=l.split()
    if f[0]=='see':names.append(f[1])
    elif f[0]=='grid':grid=list(map(int,f[1:]))
    else:cells[tuple(map(int,f[1:4]))]=f[4]
def tris(n,l):
    k=(n,l)
    if k not in tris.c:
        s=open('out/Models/%s%s.obj'%(n,'abc'[l])).read(); tris.c[k]=(s.count('\nf '),[max(abs(float(v)) for v in c) for c in zip(*[x.split()[1:4] for x in s.split('\n') if x.startswith('v ')])])
    return tris.c[k]
tris.c={}
for a in sys.argv[1:]:
    x=list(map(float,a.split(',')));e=x[:3];yaw=x[4]/32768*math.pi;pit=x[3]/32768*math.pi
    c=cells.get(tuple(int((e[k]-grid[k])//grid[3]) for k in range(3)))
    d=(math.cos(pit)*math.cos(yaw),math.cos(pit)*math.sin(yaw),math.sin(pit))
    tot=collections.Counter();num=collections.Counter();big=[]
    for p in P:
        i=names.index(p[0])
        if c and c[i]=='0':continue
        h=tris(p[0],0)[1];r=math.hypot(h[0],h[2],h[1])
        v=[p[1][k]-e[k] for k in range(3)];z=sum(v[k]*d[k] for k in range(3));dist=math.hypot(*v)
        if dist>r and z<dist*.62-r*1.2:continue   # about 90 degrees wide
        k=near.get(p[0][:4],1)
        l=min(p[3]-1,0 if z<p[2][0]*k or not p[2][0] else 1 if z<p[2][1]*k or not p[2][1] else 2)
        t=tris(p[0],l)[0];tot[p[0][:4]+'abc'[l]]+=t;num[p[0][:4]+'abc'[l]]+=1;big.append((t,p[0],'abc'[l],int(z)))
    print(a,'total',sum(tot.values())//1000,'k', {k:(v//1000,num[k]) for k,v in tot.most_common()}); print('   ',sorted(big)[:-9:-1])
