# prof.py zona [pasos_inicio] [cuadros]: reparto del tiempo de CPU por funcion
import sys;ZZ=int(sys.argv[1]);T0=sys.argv[2] if len(sys.argv)>2 else '100';NF=int(sys.argv[3]) if len(sys.argv)>3 else 60;MV=len(sys.argv)>4;sys.argv=['x','L','1','0',T0]+(['r'] if MV else [])
exec(open(__import__('os').path.dirname(__file__)+'/compare.py').read().split("if __name__")[0])
import bisect
a=Amiga(fast=FAST);snap=am_menu(a);print(am_run(a,snap,ZZ)[1])
a.prof[:]=0;s0,v0,h0=a.w('steps'),a.w('vblcnt'),a.w('shown');a.prof_on.value=1
for i in range(NF):
    t=a.w(a.gb+0x109000);key(a,0x4e,walk(t));a.want=False;a.run()
a.prof_on.value=0;ds,dv,dh=a.w('steps')-s0,a.w('vblcnt')-v0,a.w('shown')-h0
y=sorted((v,k) for k,v in a.syms.items() if a.gb+0x122000<=v<a.gb+0x160000 and not k.startswith('.L'));A=[v for v,k in y];D={}
a.prof[0]=0;nz=np.nonzero(a.prof)[0];tot=0
for i in nz:
    p=int(i)*2;c=int(a.prof[i]);tot+=c
    k='idle' if a.gb+0x404<=p<a.gb+0x47c else 'juegoCHIP' if a.gb and p<0x200000 else 'juego' if p<a.gb+0x100000 else 'hint' if p<a.gb+0x122000 else y[bisect.bisect(A,p)-1][1]
    D[k]=D.get(k,0)+c
print('pasos/s %.1f imagenes/s %.1f'%(60*ds/dv,60*dh/dv),'desc',a.w('dropped'))
for k,v in sorted(D.items(),key=lambda x:-x[1])[:22]:print('%-16s %5.1f%%  %6.2f ms/imagen'%(k,100*v/tot,1000/60*dv*v/tot/max(1,dh)))
if '-v' in __import__('os').environ.get('V',''):
    print(' '.join('%x:%.1f'%(i*2,100*int(a.prof[i])/tot) for i in np.argsort(-a.prof.astype(np.int64))[:40]))
F=__import__('os').environ.get('FN')
if F:
    lo=a.syms[F];hi=A[bisect.bisect(A,lo)];w=sorted(((int(a.prof[p//2]),p) for p in range(lo,hi,2) if a.prof[p//2]),reverse=True)[:40]
    print(' '.join('%x:%.1f'%(p,100*c/tot) for c,p in w))
