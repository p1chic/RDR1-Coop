"""Pila de un volcado de Windows (x64) vista desde un modulo. Uso: volcado.py <dmp> <modulo>"""
import sys,struct,mmap
f=open(sys.argv[1],'rb');d=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ);U=struct.unpack_from
n,dirr=U('<II',d,8);S={}
for i in range(n):
    t,s,r=U('<III',d,dirr+12*i);S[t]=(r,s)
def s_(r):l=U('<I',d,r)[0];return d[r+4:r+4+l].decode('utf-16le')
mods=[]
r=S[4][0]
for i in range(U('<I',d,r)[0]):
    b,sz=U('<QI',d,r+4+108*i);mods.append((b,sz,s_(U('<I',d,r+4+108*i+20)[0]).split('\\')[-1]))
R=[]
if 9 in S:
    r=S[9][0];c,base=U('<QQ',d,r)
    for i in range(c):
        a,l=U('<QQ',d,r+16+16*i);R.append((a,l,base));base+=l
if 5 in S:
    r=S[5][0]
    for i in range(U('<I',d,r)[0]):a,l,o=U('<QII',d,r+4+16*i);R.append((a,l,o))
R.sort()
import bisect;K=[x[0] for x in R]
def leer(a,l):
    i=bisect.bisect_right(K,a)-1
    if i>=0 and a<R[i][0]+R[i][1]:o=R[i][2]+a-R[i][0];return d[o:o+min(l,R[i][0]+R[i][1]-a)]
    return b''
def q(a):
    for b,s,m in mods:
        if b<=a<b+s:return f'{m}+{a-b:#x}'
if __name__=='__main__':
    r=S[6][0];tid,=U('<I',d,r);code,fl,rec,addr,np=U('<IIQQI',d,r+8);par=U('<4Q',d,r+40);cs,cr=U('<II',d,r+160)
    ctx=cr;regs=dict(zip('rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15 rip'.split(),U('<17Q',d,ctx+0x78)))
    print(hex(code),q(addr),[hex(x) for x in par[:np]],'hilo',tid);print({k:hex(v) for k,v in regs.items()})
    b=leer(regs['rsp'],0x1800)
    for i in range(0,len(b)-7,8):
        v=U('<Q',b,i)[0];m=q(v)
        if m and (sys.argv[2].lower() in m.lower() or 'ScriptHook' in m):print(f'rsp+{i:#x}: {m}')
