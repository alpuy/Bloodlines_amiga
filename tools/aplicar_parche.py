#!/usr/bin/env python3
"""Crea Bloodlines para Amiga 1200 a partir de tu ROM de Mega Drive (USA, 1 MB, CRC32 FB1EA6DF).
Uso: python3 aplicar_parche.py tu_rom.(zip|bin|md|gen) [carpeta de salida]
Deja bloodlines.adf (disquete autoarrancable) y Bloodlines (ejecutable para disco duro).
Sin la biblioteca lz4 (pip install lz4) la compresion tarda algo mas."""
import sys,os,zipfile,zlib,struct
H=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,H)
from empaqueta import monta
def bps(p,s):
    if p[:4]!=b'BPS1' or zlib.crc32(p[:-4])!=struct.unpack('<I',p[-4:])[0]:sys.exit('Parche danado.')
    if zlib.crc32(s)!=struct.unpack('<I',p[-12:-8])[0]:return None
    i=4
    def num():
        nonlocal i
        d=0;k=1
        while 1:
            x=p[i];i+=1;d+=(x&127)*k
            if x&128:return d
            k<<=7;d+=k
    num();num();m=num();i+=m;o=bytearray();a=b=0
    while i<len(p)-12:
        v=num();n=(v>>2)+1;c=v&3
        if c==0:o+=s[len(o):len(o)+n]
        elif c==1:o+=p[i:i+n];i+=n
        else:
            d=num();d=-(d>>1) if d&1 else d>>1
            if c==2:a+=d;o+=s[a:a+n];a+=n
            else:
                b+=d
                for _ in range(n):o.append(o[b]);b+=1
    if zlib.crc32(o)!=struct.unpack('<I',p[-8:-4])[0]:sys.exit('Error al aplicar el parche.')
    return bytes(o)
if __name__=='__main__':
    if len(sys.argv)<2:sys.exit(__doc__)
    f=sys.argv[1];out=sys.argv[2] if len(sys.argv)>2 else '.'
    if zipfile.is_zipfile(f):
        with zipfile.ZipFile(f) as z:c=[z.read(n) for n in z.namelist() if z.getinfo(n).file_size==1<<20]
    else:c=[open(f,'rb').read()]
    p=open(os.path.join(H,'..','parche','bloodlines_amiga.bps'),'rb').read()
    for s in c:
        r=bps(p,s)
        if r:
            print('Comprimiendo...',flush=True);a,e=monta(r);os.makedirs(out,exist_ok=True)
            for n,d in(('bloodlines.adf',a),('Bloodlines',e)):
                open(os.path.join(out,n),'wb').write(d);print('Creado',os.path.join(out,n))
            break
    else:sys.exit('La ROM no es la esperada: Castlevania - Bloodlines (USA), CRC32 FB1EA6DF, 1 MB.')
