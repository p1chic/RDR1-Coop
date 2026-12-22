"""Dibuja los cursores (src/cursores.h) y los iconos de Discord (arte/*.png). Uso: python generar_arte.py"""
import math
from PIL import Image,ImageDraw,ImageFilter
N,K=30,16  # cuadricula del cursor y sobremuestreo
def lienzo(n=N*K):return Image.new('RGBA',(n,n),(0,0,0,0))
A=math.radians(38)  # inclinacion: la punta queda arriba a la izquierda
def giro(pts,ox=1.6,oy=1.2):  # x: ancho, y: a lo largo desde la punta
    c,s=math.cos(A),math.sin(A);return [((ox+x*c+y*s)*K,(oy-x*s*.0+(-x*s)+y*c)*K) for x,y in pts]
def curva(f,a,b,n=24):return [f(a+(b-a)*i/n) for i in range(n+1)]
def bala():  # normal: un cartucho con la punta como puntero
    im=lienzo();d=ImageDraw.Draw(im);R=4.1;L=11
    ojiva=curva(lambda t:(-R*math.sin(t*math.pi/2)**.8,L*t**1.35),0,1)+curva(lambda t:(R*math.sin(t*math.pi/2)**.8,L*t**1.35),1,0)
    def pinta(p,c):d.polygon(giro(p),fill=c)
    fuera=[(-R-1.3,L+.5),(-R-1.3,L+17.3),(R+1.3,L+17.3),(R+1.3,L+.5)]
    borde=(22,12,8,255);pinta([(x*1.32,y-1.0+(y/L)*1.4) for x,y in ojiva],borde);pinta(fuera,borde)
    pinta(ojiva,(214,206,192,255));pinta([(x*.45-1.6*min(1,y/6),y*.98+.2) for x,y in ojiva],(250,246,236,255))
    pinta([(-R,L),(-R,L+13),(R,L+13),(R,L)],(203,146,52,255));pinta([(-R+1,L),(-R+1,L+13),(-R+3.2,L+13),(-R+3.2,L)],(246,208,120,255));pinta([(R-1.8,L),(R-1.8,L+13),(R,L+13),(R,L)],(142,88,26,255))
    pinta([(-R,L+13),(-R,L+14.1),(R,L+14.1),(R,L+13)],(92,54,18,255));pinta([(-R,L+14.1),(-R,L+16.1),(R,L+16.1),(R,L+14.1)],(222,166,70,255))
    return im
def hueso():  # Undead Nightmare: mano de esqueleto que senala; la punta del indice es el puntero
    im=Image.new('RGBA',(N,N),(0,0,0,0));px=im.load();luz,medio,sombra,borde=(240,248,206,255),(186,208,140,255),(120,150,84,255),(10,28,12,255)
    H=[(6,1,2,1),(5,2,4,5),(5,8,4,5),(5,14,4,4), (10,11,3,4),(10,16,3,2), (14,12,3,3),(14,16,3,2), (18,14,2,2),(18,17,2,2),
       (5,19,4,6),(10,19,3,7),(14,19,3,7),(18,20,2,5), (1,16,2,3),(2,20,2,3), (7,27,9,2)]
    b={(x+i,y+j):(luz if i==0 or (w>3 and i==1) else sombra if i==w-1 and w>2 else medio) for x,y,w,h in H for i in range(w) for j in range(h)}
    for x,y in b:
        for i in(-1,0,1):
            for j in(-1,0,1):
                q=(x+i,y+j)
                if q not in b and 0<=q[0]<N and 0<=q[1]<N:px[q]=borde
    for q,c in b.items():px[q]=c
    return im
def reducir(im,colores=9):
    p=im.resize((N,N),Image.BOX);a=p.getchannel('A').point(lambda v:255 if v>110 else 0)
    f=Image.new('RGB',(N,N),(0,0,0));f.paste(p.convert('RGB'));q=f.quantize(colores,dither=0).convert('RGB');q=q.convert('RGBA');q.putalpha(a);return q
def rects(p):
    px=p.load();v=set();o=[]
    for y in range(N):
        for x in range(N):
            if (x,y) in v or not px[x,y][3]:continue
            c=px[x,y];w=1
            while x+w<N and (x+w,y) not in v and px[x+w,y]==c:w+=1
            h=1
            while y+h<N and all((x+i,y+h) not in v and px[x+i,y+h]==c for i in range(w)):h+=1
            # tambien en vertical: se queda el mayor
            h2=1
            while y+h2<N and (x,y+h2) not in v and px[x,y+h2]==c:h2+=1
            if h2>w*h:w,h=1,h2
            for i in range(w):
                for j in range(h):v.add((x+i,y+j))
            o.append((x,y,w,h)+c[:3])
    return o
def icono(undead):
    S=1024;im=Image.new('RGB',(S,S));d=ImageDraw.Draw(im);c0,c1=((112,14,12),(24,6,5)) if not undead else ((34,78,30),(6,14,8))
    for r in range(800,0,-4):
        t=r/800;d.ellipse([S/2-r,S*.44-r,S/2+r,S*.44+r],fill=tuple(round(a+(b-a)*t) for a,b in zip(c0,c1)))
    def estrella(R,r,cx=S/2,cy=S/2,n=5):return [(cx+(R if i%2==0 else r)*math.sin(i*math.pi/n),cy-(R if i%2==0 else r)*math.cos(i*math.pi/n)) for i in range(2*n)]
    claro,medio,osc=((246,214,132),(206,148,58),(92,52,18)) if not undead else ((228,240,190),(158,186,116),(26,44,24))
    cy=S*.53
    d.polygon(estrella(430,196,cy=cy),fill=osc)
    for x,y in estrella(396,190,cy=cy)[::2]:d.ellipse([x-46,y-46,x+46,y+46],fill=osc);d.ellipse([x-32,y-32,x+32,y+32],fill=claro)
    d.polygon(estrella(392,176,cy=cy),fill=medio);p=estrella(392,176,cy=cy)
    for i in range(0,10,2):d.polygon([(S/2,cy),p[i],p[i-1]],fill=claro)
    d.ellipse([S/2-150,cy-150,S/2+150,cy+150],fill=osc);d.ellipse([S/2-132,cy-132,S/2+132,cy+132],fill=medio)
    if undead:  # calavera
        h=(244,248,224);d.ellipse([S/2-92,cy-108,S/2+92,cy+54],fill=h);d.rounded_rectangle([S/2-54,cy+20,S/2+54,cy+98],18,fill=h)
        for s in(-1,1):d.ellipse([S/2+s*40-27,cy-44,S/2+s*40+27,cy+14],fill=osc)
        d.polygon([(S/2,cy+14),(S/2-13,cy+42),(S/2+13,cy+42)],fill=osc)
        for x in(-27,0,27):d.line([(S/2+x,cy+58),(S/2+x,cy+98)],fill=osc,width=7)
    else:  # dos sombreros: cooperativo
        for dx,dy,t in((-34,-30,1),(36,34,1)):
            x,y=S/2+dx,cy+dy;d.ellipse([x-84,y+4,x+84,y+42],fill=(24,12,8));d.polygon([(x-46,y+22),(x-38,y-42),(x-12,y-50),(x,y-40),(x+12,y-50),(x+38,y-42),(x+46,y+22)],fill=(24,12,8));d.line([(x-44,y+10),(x+44,y+10)],fill=(178,34,26),width=11)
    return im.resize((512,512),Image.LANCZOS)
L=['// Generado por herramientas/generar_arte.py: no editar. Cada cursor son rectangulos sobre una cuadricula de %d.'%N,'#pragma once','#include <cstdint>','struct TrozoCursor { uint8_t x, y, w, h, r, g, b; };']
v=Image.new('RGB',(960,420),(60,40,32));x=0
for n,f in(('NORMAL',bala),('UNDEAD',hueso)):
    p=f() if f is hueso else reducir(f(),7);r=rects(p);print(n,len(r),'rectangulos, primero',r[0])
    L.append('inline constexpr TrozoCursor CURSOR_%s[] = {'%n);L+=['    '+' '.join('{%d,%d,%d,%d,%d,%d,%d},'%q for q in r[i:i+6]) for i in range(0,len(r),6)];L.append('};')
    g=p.resize((N*12,N*12),Image.NEAREST);v.paste(g,(x+20,20),g);s=p.resize((N,N));v.paste(s,(x+400,40),s);x+=480
open('src/cursores.h','w',encoding='utf-8',newline='').write('\n'.join(L)+'\n');v.save('obj/cursores.png')
for n,u in(('historia',0),('undead',1)):icono(u).save('arte/%s.png'%n)
o=Image.new('RGB',(1500,512));o.paste(v.resize((476,208)),(0,0));o.paste(Image.open('arte/historia.png'),(476,0));o.paste(Image.open('arte/undead.png'),(988,0));o.save('obj/arte.png')
