"""Pinta un volcado de llamadas de dibujo (pruebas\\tmp\\esc\\*\\*.txt) sobre una imagen. Uso: ver_menu.py <fondo> <salida.png> <volcado>..."""
import os,sys,glob
from PIL import Image,ImageDraw,ImageFont
W,H=1920,1080
ims=[]
for v in sys.argv[3:]:
    im=Image.open(sys.argv[1]).convert('RGB');k=max(W/im.width,H/im.height);im=im.resize((round(im.width*k),round(im.height*k)));x=(im.width-W)//2;im=im.crop((x,0,x+W,H)).convert('RGBA')
    for l in open(v,encoding='utf-8'):
        p=l.rstrip('\n').split('|',11);x,y,w,h,t=map(float,p[1:6]);r,g,b,a,al=map(int,p[6:11]);c=Image.new('RGBA',(W,H));d=ImageDraw.Draw(c)
        if p[0]=='S':
            n=glob.glob(os.path.join(os.path.dirname(v),f'sprite_{al}_*.rgba'))[0];sw,sh=map(int,n[:-5].split('_')[-2:]);q=Image.frombytes('RGBA',(sw,sh),open(n,'rb').read()).resize((round(w*W),round(h*H)),Image.LANCZOS);c.paste(q,(round((x-w/2)*W),round((y-h/2)*H)))
        elif p[0]=='R':d.rectangle([(x-w/2)*W,(y-h/2)*H,(x+w/2)*W-1,max((y+h/2)*H-1,(y-h/2)*H)],fill=(r,g,b,a))
        else:
            f=ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf',round(t*H*.78));n=d.textlength(p[11],font=f);d.text((x*W-(n/2 if al==1 else n if al==2 else 0),y*H),p[11],font=f,fill=(r,g,b,a),stroke_width=1,stroke_fill=(0,0,0,a))
            fin=x*W+(n if al==0 else 0)
            if al==0 and .055<=x<.45 and fin>.455*W:print('SE SALE:',v,p[11])
        im=Image.alpha_composite(im,c)
    ims.append(im.convert('RGB').resize((W//2,H//2)))
c=2 if len(ims)>1 else 1;o=Image.new('RGB',(W//2*c,H//2*((len(ims)+c-1)//c)))
for i,m in enumerate(ims):o.paste(m,(i%c*W//2,i//c*H//2))
o.save(sys.argv[2])
