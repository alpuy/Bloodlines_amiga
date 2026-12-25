# carga el port recien construido en la A1200 emulada
import subprocess
from am import *
def load(a,chiphi=0x1ffd00,base=None):
    """copia el port ya enlazado; con base (memoria fast) aplica la tabla de reubicacion"""
    if base is None:base=0x200000 if a.fast else 0
    for l in subprocess.run(['m68k-linux-gnu-nm',B+'/port.elf'],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3:v=int(p[0],16);a.syms[p[2]]=v+base
    S=a.syms;im=bytearray(open(B+'/prog.bin','rb').read().ljust(0x122000,b'\0')+open(B+'/port.bin','rb').read())
    if base:
        t=open(B+'/reloc.bin','rb').read();i=p=0
        while 1:
            d=t[i];i+=1
            if not d:
                d=int.from_bytes(t[i:i+4],'big');i+=4
                if not d:break
            p+=d;struct.pack_into('>H',im,p*2,struct.unpack_from('>H',im,p*2)[0]+(base>>16)&0xffff)
    lo=S['_end'] if not base else 0x100000
    t=bytes([0x70,2,0x72,(1 if base else 0)|(2 if HZ==50 else 0)|(4 if os.environ.get('MEDIO')=='1' else 0)])+b'\x20\x7c'+struct.pack('>I',lo)+b'\x22\x7c'+struct.pack('>I',chiphi)+b'\x4e\xf9'+struct.pack('>I',S['_start'])
    a.gb=base
    return a.boot(([(base,im)] if base else [])+[(0,im[:0x100000] if base else im),(0x1ffe00,t)],0x1ffe00)
def step(a,n,pic=None):
    for i in range(n):
        a.want=(i==n-1) and pic is not None;a.run()
    if pic:a.shot(pic,1)
G=lambda a,x:(x&0xfffff)|0x100000|a.gb       # direccion de la RAM del juego
def st(a):
    r={k:a.w(k) for k in('steps','shown','vblcnt','crashvec','dropped')};r['crash']=hex(a.l_('crashpc'));r['z']=(a.w(G(a,0x9002)),a.w(G(a,0x90d0)),a.w(G(a,0xfb2a)));return r
