# azar.py semilla segundos "zonas": juega con mandos al azar y vigila cuelgues, excepciones y pantallas congeladas
import sys,time,random;SEED=int(sys.argv[1]);SEC=int(sys.argv[2]);ZS=list(map(int,sys.argv[3].split()));sys.argv=['x','L','1','0','100']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
random.seed(SEED);a=Amiga(fast=FAST);snap=am_menu(a);t0=time.time();tot=0
K=[0x4c,0x4d,0x4f,0x4e,0x4e,0x4e,0x32,0x33,0x31]
for z in ZS:
    a.restore(snap);ini=0;bad='';s=sh=a.w('shown');still=0;ls=a.w('steps');lst=0;mx=0
    n=int(SEC*60/len(ZS))
    for f in range(n):
        if not ini:
            if a.w(a.gb+0x109002)!=9:a.ww(a.gb+0x10fb2a,z)
            elif a.w(a.gb+0x1090d0)>=4:ini=1
            key(a,0x44,f%60<6)
        elif f%8==0:
            for k in K:key(a,k,random.random()<(.55 if k==0x4e else .25))
            key(a,0x44,random.random()<.004)
        a.want=False;a.run()
        q=a.w('shown');still=0 if q!=s else still+1;s=q;q=a.w('steps');lst=0 if q!=ls else lst+1;ls=q;mx=max(mx,still)
        if a.w('crashvec'):bad='CRASH vec %x pc %x'%(a.w('crashvec'),a.l_('crashpc'));break
        if lst>240:bad='logica parada';break
        if still>400 and a.w(a.gb+0x10fbe6)&0x40:bad='imagen parada, estado %d/%d'%(a.w(a.gb+0x109002),a.w(a.gb+0x109004));break
    tot+=f;print(SEED,'zona',z,'cuadros',f,'max sin imagen',mx,'desc',a.w('dropped'),'estado',a.w(a.gb+0x109002),'zona final',a.w(a.gb+0x10fb2a),bad or 'bien',flush=True)
    if bad:a.want=True;a.run();a.shot(SH+'/mal_%d_%d.png'%(SEED,z),1)
print(SEED,'%.0f s reales'%(time.time()-t0))
