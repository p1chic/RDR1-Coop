"""Comprueba que todo texto en pantalla (T("...") y F("...")) esta en src/textos.h con sus seis idiomas."""
import glob,re,sys
t=open('src/textos.h',encoding='utf-8').read();tabla={};mal=[]
for l in re.findall(r'^    \{("[^\n]*)\},$',t,re.M):
    c=re.findall(r'"([^"]*)"',l);tabla[c[0]]=c
    if len(c)!=6 or not all(c):mal.append('faltan idiomas: '+c[0])
    if len({x.count('{}') for x in c})!=1:mal.append('huecos distintos: '+c[0])
    for x in c:
        try:x.encode('latin-1')
        except UnicodeError:mal.append('letra que no se dibuja: '+x)
todo=''
for f in glob.glob('src/*'):
    if f.endswith(('textos.h','natives.h')):continue
    s=open(f,encoding='utf-8').read();todo+=s
    for k in re.findall(r'\b[TF]\("([^"]*)"',s):
        if k not in tabla:mal.append(f+': sin traducir: '+k)
for k in re.findall(r'\{\d+, "([^"]*)"',open('src/personajes.h',encoding='utf-8').read()):
    if re.search(r'[áéíóúñ]|EE\.|\b(de|el|zombi|grande|Viejo|Soldado|Ayudante)\b',k,re.I) and k not in tabla and k not in('Vincente de Santa','Agustín Allende'):mal.append('personaje sin traducir: '+k)
mal+=['no se usa: '+k for k in tabla if '"%s"'%k not in todo]
print('\n'.join(mal) or 'textos: %d en 6 idiomas, bien'%len(tabla));sys.exit(bool(mal))
