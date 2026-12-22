import sys,re,struct,json,bisect,collections
d=open(sys.argv[1],'rb').read()
pe=struct.unpack_from('<I',d,0x3c)[0];n=struct.unpack_from('<H',d,pe+6)[0];o=pe+24+struct.unpack_from('<H',d,pe+20)[0]
sec=[struct.unpack_from('<IIII',d,o+40*i+8) for i in range(n)]
def off(r):
    for vs,va,rs,rp in sec:
        if va<=r<va+rs:return rp+r-va
def cs(r):
    f=off(r);return d[f:d.index(b'\0',f)].decode('latin1')
ir=struct.unpack_from('<I',d,pe+24+112+8)[0];f=off(ir);L=[]
while True:
    e=struct.unpack_from('<IIIII',d,f)
    if not e[3]:break
    L.append(cs(e[3]));f+=20
print('imports:',L)
pd=sec[3];F=[]
for i in range(0,pd[0]-11,12):
    a,b,_=struct.unpack_from('<III',d,pd[3]+i)
    if a:F.append((a,b))
F.sort();st=[a for a,_ in F]
def size(r):
    i=bisect.bisect_right(st,r)-1
    return F[i][1]-F[i][0] if i>=0 and F[i][0]==r else None
T0,tva,tl=sec[0][3],sec[0][1],sec[0][2];T=d[T0:T0+tl]
N=json.load(open(sys.argv[2]));H={int(h,16):(ns,v['name']) for ns,g in N.items() for h,v in g.items()}
P=re.compile(rb'\xb9(....)',re.S);R={};pat=collections.Counter()
i=0
for m in re.finditer(rb'(?=\xba(....))',T,re.S):
    h=struct.unpack('<I',m.group(1))[0]
    if h in H and h not in R:
        a=m.start();best=None
        for k in (a-7,):
            if T[k:k+3]==b'\x4c\x8d\x05':
                best=k+tva+7+struct.unpack_from('<i',T,k+3)[0];pat[k-a]+=1;break
        R[h]=best
R={h:r for h,r in R.items() if r}
print('registradas',len(R),'de',len(H),pat.most_common(4))
def desc(r):
    if r is None:return 'sin handler'
    s=size(r);b=d[off(r):off(r)+14]
    return f'{r:#x} size={s if s else "hoja"} {b.hex()}'
cnt=collections.defaultdict(collections.Counter)
for h,(ns,nm) in H.items():
    r=R.get(h,'x');b=d[off(r):off(r)+3] if isinstance(r,int) else b''
    k='ausente' if r=='x' else '?' if r is None else 'vacia' if b[:1]==b'\xc3' or b[:3]==b'\xc2\x00\x00' else 'codigo';cnt[ns][k]+=1
for ns in('NET','NET2','NET_UI','NET_STATS','ACTOR','OBJECT','STREAM','CUTSCENE','TASKS','ENTITY'):print(ns,dict(cnt[ns]))
print('total',sum(cnt.values(),collections.Counter()))
for h,(ns,nm) in sorted(H.items(),key=lambda x:x[1]):
    if ns in('NET','NET2') or re.search(r'^(CREATE_ACTOR_IN|TELEPORT_ACTOR|ZOMBIEMODE_EN|IS_DLC_ZOMBIEP|LAUNCH_NEW_SCRIPT$|TASK_SHOOT_AT_COORD$|SET_PLAYER_PADINDEX|GET_ACTOR_VELOC)',nm):
        r=R.get(h,'x');print(nm,'AUSENTE' if r=='x' else desc(r))

import collections as C
same=C.Counter(R.values());print('handlers compartidos',[(hex(a),c,d[off(a):off(a)+16].hex()) for a,c in same.most_common(5)])
sys.stdout.flush()
