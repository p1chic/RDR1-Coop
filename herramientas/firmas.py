"""Desensambla handlers de nativas de RDR.exe con dumpbin. Uso: firmas.py <RDR.exe> <natives.json> <dumpbin> NOMBRE..."""
import sys,re,struct,json,subprocess,bisect
from concurrent.futures import ThreadPoolExecutor
exe,nj,db=sys.argv[1:4]
d=open(exe,'rb').read();pe=struct.unpack_from('<I',d,0x3c)[0];B=struct.unpack_from('<Q',d,pe+48)[0]
o=pe+24+struct.unpack_from('<H',d,pe+20)[0];vs,va,rs,rp=struct.unpack_from('<IIII',d,o+8)
names={v['name']:int(h,16) for g in json.load(open(nj)).values() for h,v in g.items()}
def find(h):
    k=struct.pack('<I',h);i=-1
    while True:
        i=d.find(b'\xba'+k+b'\xe8',i+1)
        if i<0:return None
        if d[i-7:i-4]==b'\x4c\x8d\x05':return i-rp+va+struct.unpack_from('<i',d,i-4)[0]
def dis(r,n=0x90):
    t=subprocess.run([db,'/nologo','/disasm:nobytes',f'/range:{B+r:#x},{B+r+n:#x}',exe],capture_output=True,text=True).stdout
    out=[]
    for l in t.splitlines():
        m=re.match(r'\s+([0-9A-F]{16}): (.*)',l)
        if m:
            if m[2]=='int 3' and out:break
            out.append(f'   {int(m[1],16)-B:x}: {re.sub(" +"," ",m[2])}')
    return '\n'.join(out)
def one(n):
    r=int(n,16) if n.startswith('0x') else find(names[n])
    return f'## {n} {r and hex(r)}\n'+(dis(r) if r else '')
with ThreadPoolExecutor(6) as p:print('\n'.join(p.map(one,sys.argv[4:])))
