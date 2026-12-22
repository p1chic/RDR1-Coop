"""Lee constantes, tablas y código de una DLL x64. Uso: shook.py <dll> <asm de dumpbin> f:RVA:n flotantes | v:RVA:n tabla | c:RVA:bytes codigo | s:RVA texto"""
import sys,struct,re
d=open(sys.argv[1],'rb').read();pe=struct.unpack_from('<I',d,0x3c)[0];ns=struct.unpack_from('<H',d,pe+6)[0];o=pe+24+struct.unpack_from('<H',d,pe+20)[0]
B=struct.unpack_from('<Q',d,pe+48)[0]
S=[struct.unpack_from('<IIII',d,o+40*i+8) for i in range(ns)]
def fo(r):
    for vs,v,rs,rp in S:
        if v<=r<v+rs:return rp+r-v
L=None
for a in sys.argv[3:]:
    t,r,*n=a.split(':');r=int(r,16);n=int(n[0],0) if n else 1
    print('##',a)
    if t=='f':print(struct.unpack_from(f'<{n}f',d,fo(r)))
    if t=='v':print([hex(x-B) for x in struct.unpack_from(f'<{n}Q',d,fo(r))])
    if t=='s':print(d[fo(r):fo(r)+200].split(b'\0')[0])
    if t=='c':
        L=L or [(int(m[1],16)-B,re.sub(' +',' ',m[2])) for m in (re.match(r'  ([0-9A-F]{16}): (.*)',l) for l in open(sys.argv[2],errors='replace')) if m]
        for x,y in L:
            if r<=x<r+n and not re.search(r'^int 3|movaps xmmword|^push|^pop',y):print(f'{x:x}: {y}')
