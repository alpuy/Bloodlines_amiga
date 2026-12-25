# teclas.py semilla zona... : cambia de modo con F1-F4 en plena partida, quieto; mide ritmo y guarda una captura por modo. Luego cambia al azar
import sys,os,random;azar=random.Random(int(sys.argv[1]));ZS=list(map(int,sys.argv[2:]));sys.argv=['x','L','1','0','100']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
if ZS:a=Amiga(fast=True);snap=am_menu(a);S=a.syms
if not ZS:                                        # sin zonas: presentacion, titulo y menus
    a=Amiga(fast=True);load(a);S=a.syms;v=0
    for f in range(4000):
        k=0x50+f//40%4;key(a,k,f%40<6);key(a,0x44,f>2500 and f%90<6);a.want=False;a.run()
        if a.w('crashvec'):break
    print('menus: estado',a.w(a.gb+0x109002),'pasos',a.w('steps'),'crash',a.w('crashvec'),'desc',a.w('dropped'));sys.exit()
def corre(n,anda=False,want=False):
    for i in range(n):
        if anda:key(a,0x4e,walk(a.w(a.gb+0x109000)))
        a.want=want and i==n-1;a.run()
def pulsa(k):key(a,0x4f+k,1);corre(6);key(a,0x4f+k,0)
def hz():return 50 if a.b('pal50') else 60
for z in ZS:
    am_run(a,snap,z);T_=[]
    for nom,ks in (('F2',[2]),('F4',[4]),('F1',[1]),('F3',[3]),('F2+F4',[2,4]),('F3',[3]),('F1',[1])):
        for k in ks:pulsa(k)
        corre(60);h0,s0,v0=a.w('shown'),a.w('steps'),a.w('vblcnt');corre(100,want=True);dv=(a.w('vblcnt')-v0)&0xffff
        T_.append('%s: %d Hz %s img %.0f pasos %.0f'%(nom,hz(),'fijas' if a.b('medio') else 'max',hz()*((a.w('shown')-h0)&0xffff)/dv,hz()*((a.w('steps')-s0)&0xffff)/dv))
        Image.fromarray(a.frame).save(SH+'/t%02d_%d.png'%(z,len(T_)))
    print('zona',z,' | '.join(T_),'crash',a.w('crashvec'),'desc',a.w('dropped'),flush=True)
    peor=0;q=0;u=a.w('shown')
    for i in range(60):
        pulsa(azar.randint(1,4));
        for j in range(azar.randint(1,25)):
            corre(1,True);n=a.w('shown');q=0 if n!=u else q+1;u=n;peor=max(peor,q)
        if a.w('crashvec'):break
    s0=a.w('steps');corre(50);print('zona',z,'60 cambios al azar andando: max cuadros sin imagen',peor,'pasos en 50 cuadros',(a.w('steps')-s0)&0xffff,'crash',a.w('crashvec'),'desc',a.w('dropped'),'estado',a.w(a.gb+0x109002),flush=True)
