# arranque.py stock|fast|clave=valor...: arranca el disquete construido y comprueba que el juego corre
import sys,time;from am import *
fast='fast' in sys.argv;o={k:v.encode() for k,v in(x.split('=') for x in sys.argv[1:] if '=' in x)}
a=Amiga(fast=fast,adf=B+'/bloodlines.adf',**o);tag=sys.argv[1]
S={l.split()[2]:int(l.split()[0],16) for l in subprocess.run(['m68k-linux-gnu-nm',B+'/port.elf'],capture_output=True,text=True).stdout.splitlines() if len(l.split())==3} if 'subprocess' in globals() else {}
if not S:
    import subprocess
    S={l.split()[2]:int(l.split()[0],16) for l in subprocess.run(['m68k-linux-gnu-nm',B+'/port.elf'],capture_output=True,text=True).stdout.splitlines() if len(l.split())==3}
bases=[0] if not fast else [x<<16 for x in range(0x20,0xa0)];t0=time.time();ini=None;pic=0
for f in range(9000):
    a.want=f%50==0 or f==8999;a.run()
    if a.want and f in(300,700,1100):a.shot(SH+'/arr_%s_%d.png'%(tag,f),1)
    if ini is None and f%10==0:
        for g in bases:
            if a.rd(g+0x122000,2)==b'\x46\xfc' and a.w(g+S['steps'])>5:ini=f;gb=g;s0=a.w(g+S['steps']);break
    if ini is not None and f==ini+600:
        n=a.w(gb+S['steps'])-s0;print(tag,'arranca en %d cuadros'%ini,'base %x'%gb,'pasos en 600 cuadros',n,'cpu',a.b(gb+S['cputype']),'bigmem',a.b(gb+S['bigmem']),'crash',a.w(gb+S['crashvec']),'imagenes',a.w(gb+S['shown']));a.want=True;a.run();a.shot(SH+'/arr_%s_fin.png'%tag,1);break
    if time.time()-t0>45:print(tag,'NO arranca; cuadro',f,'pc %x'%a.reg(16) if 1 else '');a.want=True;a.run();a.shot(SH+'/arr_%s_fin.png'%tag,1);break
