#!/usr/bin/env python3
"""Construye el port a partir de tu ROM.
Uso: python3 build.py [rom.(zip|bin|md|gen)]      resultado en build/ (sin ROM: reutiliza la ya extraida)"""
import os,subprocess,sys,zipfile,zlib
H=os.path.dirname(os.path.abspath(__file__));B=os.environ.setdefault('BUILD',os.path.join(H,'build'));P=os.environ.get('CROSS','m68k-linux-gnu-')
b=lambda f:os.path.join(B,f)
s=lambda f:os.path.join(H,'src',f)
CF='-m68020 -O2 -fomit-frame-pointer -ffreestanding -fno-builtin -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-strict-aliasing -Wall -Wno-misleading-indentation'.split()
def run(*a):
    r=subprocess.run(a,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
    if r.returncode:sys.exit(r.stdout+r.stderr+'\nFallo: '+' '.join(a))
    if 'warning:' in r.stderr and 'ld' not in a[0]:print(r.stderr)
    return r.stdout
def tool(n,*a):return run(sys.executable,os.path.join(H,'tools',n),*a)
def rom(f):
    if zipfile.is_zipfile(f):
        with zipfile.ZipFile(f) as z:c=[z.read(n) for n in z.namelist() if z.getinfo(n).file_size==1<<20]
    else:c=[open(f,'rb').read()]
    for d in c:
        if zlib.crc32(d)==0xFB1EA6DF:return d
    sys.exit('La ROM no es la esperada: Bloodlines (USA), 1 MB, CRC32 FB1EA6DF.')
def main():
    os.makedirs(B,exist_ok=True)
    if len(sys.argv)>1 and sys.argv[1]!='-v':
        d=rom(sys.argv[1]);open(b('game.bin'),'wb').write(d);open(b('z80.bin'),'wb').write(d[0xec500:0xee500])
        for t in('trace.py','classify.py','z80to68k.py'):tool(t)
    tool('mksint.py')
    for f,o in(('vdp.S','vdp.o'),('engine.c','engine.o'),('sound.S','sound.o'),('sint.c','sint.o')):run(P+'gcc',*CF,'-DSNDCHIP=%d'%(12288),'-I',B,'-c',s(f),'-o',b(o))
    imgs=[]
    for base,suf in((0,''),(0x1230000,'_r')):
        run(P+'ld','--no-warn-rwx-segments','-T',s('port.ld'),'--defsym','BASE=0x%x'%base,b('vdp.o'),b('engine.o'),b('sound.o'),b('sint.o'),'-o',b('port'+suf+'.elf'))
        run(P+'objcopy','-O','binary','-j','.text',b('port'+suf+'.elf'),b('port'+suf+'.bin'))
        t=tool('patchrom.py','%x'%base,suf);print(t if not suf and '-v' in sys.argv else '',end='')
        imgs.append((open(b('prog'+suf+'.bin'),'rb').read(),open(b('port'+suf+'.bin'),'rb').read()))
    # tabla de reubicacion: palabras altas que cambian con la base
    R=[]
    for (x,y),o in zip(zip(imgs[0],imgs[1]),(0,0x122000)):
        assert len(x)==len(y)
        for i in range(0,len(x),2):
            if x[i:i+2]!=y[i:i+2]:
                assert int.from_bytes(y[i:i+2],'big')-int.from_bytes(x[i:i+2],'big')==0x123,(hex(o+i),x[i:i+2].hex(),y[i:i+2].hex());R.append((o+i)//2)
    # deltas en palabras: un byte 1..255; 0 = sigue delta de 32 bits
    o=bytearray();p=0
    for w in R:
        d=w-p;p=w
        o+=bytes([d]) if 0<d<256 else b'\0'+d.to_bytes(4,'big')
    o+=b'\0'+b'\0'*4;open(b('reloc.bin'),'wb').write(o)
    print('motor',len(imgs[0][1]),'reubicaciones',len(R),'tabla',len(o))
    # cargador, disquete y ejecutable
    import struct
    for f in('loader','boot'):
        run(P+'gcc','-m68030','-c',s(f+'.S'),'-o',b(f+'.o'));run(P+'ld','--no-warn-rwx-segments','-Ttext','0','-e','0',b(f+'.o'),'-o',b(f+'.elf'));run(P+'objcopy','-O','binary','-j','.text',b(f+'.elf'),b(f+'.bin'))
    parts=[open(b(f+'.bin'),'rb').read() for f in('prog','port','reloc','loader','boot')]
    fin=[int(l.split()[0],16) for l in run(P+'nm',b('port.elf')).splitlines() if l.endswith(' _end')][0]
    open(b('bruto.bin'),'wb').write(b''.join(parts)+struct.pack('>6I',*map(len,parts),fin))
    for d in('parche','html'):os.makedirs(os.path.join(H,d),exist_ok=True)
    print(tool('mkbps.py','bruto.bin',os.path.join(H,'parche','bloodlines_amiga.bps'),'0'),end='');tool('mkhtml.py')
    print(tool('empaqueta.py',b('bruto.bin'),b('bloodlines.adf'),b('Bloodlines')),end='')
if __name__=='__main__':main()
