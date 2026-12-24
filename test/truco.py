# truco.py modo: titulo|menu|no : START con ARRIBA mantenido; recibe golpes y cae al vacio, y comprueba vida y vidas
import sys,os;MODO=sys.argv[1];sys.argv=['x','L','1','0','100']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
UP,ST=0x4c,0x44
a=Amiga(fast=True);load(a);g=a.gb;S=lambda:(a.w(g+0x9002+0x100000),a.w(g+0x9004+0x100000))
def r(n=1):
    for i in range(n):a.want=False;a.run()
def pulsa(up):
    if up:key(a,UP,1);r(12)
    key(a,ST,1);r(5);key(a,ST,0);r(5);key(a,UP,0);r(5)
for f in range(1500):
    r()
    if S()[0]==1:key(a,ST,f%20<5)          # salta la introduccion
    elif S()[0]==2:
        key(a,ST,0)
        if S()[1]>=6:break
r(20);pulsa(MODO=='titulo')
for f in range(400):
    r()
    if S()==(4,6):break
r(20);pulsa(MODO=='menu');z=int(os.environ.get('Z','53'))
for f in range(3000):
    if a.w(g+0x109002)!=9:a.ww(g+0x10fb2a,z)
    elif a.w(g+0x1090d0)>=4:break
    key(a,ST,f%60<6);r()
key(a,ST,0);v=[];l=[];est=[];rs=np.random.RandomState(3)
for f in range(1500):
    if f%30==0:
        for k,p in((0x4e,.8),(0x4f,.15),(0x32,.4)):key(a,k,rs.rand()<p)
    r();v.append(a.w(g+0x109c10));l.append(a.w(g+0x10fb2e));e=S()[0],a.w(g+0x1090d0),a.w(g+0x10fb2a)
    if not est or est[-1][1:]!=e:est.append((f,)+e)
print(MODO,'zona',z,'vida min',min(v),'max',max(v),'vidas',sorted(set(l)),'crash',a.w('crashvec'),'estados',est[:14],flush=True)
a.want=True;a.run();Image.fromarray(a.frame).save(SH+'/truco_%s_%d.png'%(MODO,z))
