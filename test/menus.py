# menus.py guion: recorre las pantallas que no son fases y busca capas mal puestas (usa prio.py); guion: inicio|clave|opciones|final
import sys,os;QUE=sys.argv[1];sys.argv=['x','1']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/prio.py').read().split("if __name__=='__main__'")[0])
a=Amiga(fast=True);load(a);rapida(a);g=a.gb+0x100000;hist=collections.deque(maxlen=7);fotos=[];R_={}
def est():return a.w(g+0x9002),a.w(g+0x9004)
def corre(n,teclas=lambda f:()):
    for f in range(n):
        k=teclas(f)
        for x in(0x44,0x4c,0x4d,0x4e,0x31,0x32):key(a,x,x in k)
        q=corre.q%30;corre.q+=1;a.want=q==29;a.run()
        if q>=23:hist.append(estado(a))
        if q==29:
            im=np.asarray(a.frame)[OY:OY+224,OX:OX+320].astype(int);R=min((mira(s,im) for s in hist),key=lambda R:R[1].sum());c=int((R[3]>0).sum());e=est();k_=e[0]
            tp=collections.Counter((('ABSf')[i]+'>'+('ABSf')[j]) for i in range(4) for j in range(4) for _ in range(int(((R[2]==i)&(R[3]==j+1)).sum())))
            u=R_.setdefault(k_,[0,0,None,0,collections.Counter()]);u[0]+=1;u[4]+=tp
            if c>=u[1]:u[1]=c;u[2]=np.concatenate([R[0].astype(np.uint8),im.astype(np.uint8)],1);u[3]=int(R[1].sum())
corre.q=0;ST=lambda f:(0x44,) if f%60<5 else ()
def hasta(c,n=2500,t=ST):
    for i in range(n):
        if c(est()):return True
        corre(1,lambda f:t(i))
if QUE=='inicio':corre(3300)                                   # presentacion y titulo solos
elif QUE=='final':
    corre(200);hasta(lambda e:e[0]==9);corre(120);a.ww(g+0x9002,int(os.environ.get('E','11')));a.ww(g+0x9004,0);a.ww(g+0x9006,0);corre(1500)
else:
    hasta(lambda e:e==(4,6));corre(20)
    for i in range(1 if QUE=='clave' else 2 if QUE=='opciones' else 0):corre(6,lambda f:(0x4d,));corre(10)
    corre(200,lambda f:(0x44,) if f<5 else ());corre(500,lambda f:((0x4e,) if f%50<5 else (0x4d,) if 25<f%50<30 else ()))
    if QUE=='partida':hasta(lambda e:e[0]==9);corre(200)
for k,u in sorted(R_.items()):
    print(QUE,'estado',k,'muestras',u[0],'peor',u[1],'otros colores',u[3],dict(u[4].most_common(4)));Image.fromarray(u[2]).save(SH+'/men_%s_%d.png'%(QUE,k))
