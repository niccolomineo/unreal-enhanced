# weigh.py <package.u>: what a package is made of: megabytes by class, and by the first letters of the names
import struct,sys,collections
d=open(sys.argv[1],'rb'); h=d.read(64); tag,ver,flags,nn,no,en,eo,inn,io=struct.unpack('<IiIiiiiii',h[:36])
d.seek(0,2); size=d.tell()
def ci(b,p):
    x=b[p]; p+=1; neg=x&128; v=x&63; s=6
    if x&64:
        while True:
            x=b[p]; p+=1; v|=(x&127)<<s; s+=7
            if not x&128: break
    return (-v if neg else v),p
d.seek(no); b=d.read(min(size-no,60_000_000)); p=0; names=[]
for i in range(nn): l,p=ci(b,p); names.append(b[p:p+l-1].decode('latin1')); p+=l+4
d.seek(io); b=d.read(2_000_000); p=0; imp=[]
for i in range(inn): a,p=ci(b,p); c,p=ci(b,p); p+=4; n,p=ci(b,p); imp.append(names[n])
d.seek(eo); b=d.read(20_000_000); p=0; cls=collections.Counter(); kind=collections.Counter(); num=collections.Counter()
for i in range(en):
    c,p=ci(b,p); s,p=ci(b,p); p+=4; n,p=ci(b,p); p+=4; z,p=ci(b,p)
    if z: o,p=ci(b,p)
    k=imp[-c-1] if c<0 else 'Class' if c==0 else '?'; cls[k]+=z; num[k]+=1; kind[k+' '+names[n][:4]]+=z
print('%.0f MB'%(size/1e6),{k:(round(v/1e6,1),num[k]) for k,v in cls.most_common(8)}); print({k:round(v/1e6,1) for k,v in kind.most_common(24)})
