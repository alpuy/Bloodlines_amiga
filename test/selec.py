# selec.py c1,c2,... : pantalla de seleccion de personaje, Mega Drive | A1200, esos pasos despues de entrar (DER=1 elige al otro)
import sys;T_=[int(x) for x in sys.argv[1].split(',')];sys.argv=['x','L','1','0','100']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
from lr import DOWN,RIGHT as RI
T=T_
D2=os.environ.get('DER')=='1'
def guion(st,n,t):                 # (START, ABAJO)
    if st!=6:return n%60<5,False
    return False,D2 and 100<=t<106
c=Core(GX,B);c.load(B+'/game.bin');rw=lambda q:struct.unpack('<H',c.mem('work_ram',2,q))[0]
def corre(leer,teclas,paso,foto,off):
    t0=None;out={};n=0
    for f in range(4000):
        st=leer(0x9002);k=leer(0x9000)
        if st==6 and t0 is None:t0=k
        t=0 if t0 is None else (k-t0)&0xffff
        teclas(*guion(st,k if st else 30,t));w=[x for x in T if t0 is not None and t>=x and x not in out];paso(bool(w))
        if w:out[w[0]]=(foto(),leer(0x9002),leer(0x9004))
        if len(out)==len(T):break
    return out
def pm(w):c.want=w;c.run()
def km(s,d):c.keys=({START} if s else set())|({DOWN} if d else set())
m=corre(rw,km,pm,lambda:Image.fromarray(c.frame).copy(),0)
a=Amiga(fast=FAST);load(a);g=a.gb+0x100000
def pa(w):a.want=w;a.run()
def ka(s,d):key(a,0x44,s);key(a,0x4d,d)
h=corre(lambda q:a.w(g+q),ka,pa,lambda:Image.fromarray(a.frame).copy(),0)
W=Image.new('RGB',(1280,448*len(T)))
for i,t in enumerate(T):
    if t in m:W.paste(m[t][0].resize((640,448)),(0,448*i));print(t,'md',m[t][0].size,m[t][1:],end=' ')
    if t in h:x=h[t][0].crop((OX,OY,OX+320,OY+224));W.paste(x.resize((640,448),0),(640,448*i));print('am',h[t][1:])
W.save(SH+'/selec%s.png'%('2' if D2 else ''))
