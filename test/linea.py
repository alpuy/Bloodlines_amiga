# linea.py zona: velocidad cada 15 cuadros andando, para ver en que momento baja
import sys,os,collections;ZN=int(sys.argv[1]);sys.argv=['x','L','1','0','100','r']
exec(open('test/compare.py').read().replace('__file__',repr(os.path.abspath('test/compare.py'))).split("if __name")[0])
a=Amiga(fast=True);snap=am_menu(a);S=a.syms;am_run(a,snap,ZN);a.prof_on.value=1
A=[(v,k) for k,v in S.items()];A.sort()
for w in range(24):
    v,h,s=a.w('vblcnt'),a.w('shown'),a.w('steps');mx=0;l=h;c=0
    for i in range(15):
        key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run()
        n=a.w('shown');c=0 if n!=l else c+1;l=n;mx=max(mx,c)
    dv=(a.w('vblcnt')-v)&0xffff
    print('linea',w,'zona',a.w(a.gb+0x10fb2a),'estado',a.w(a.gb+0x109002),a.w(a.gb+0x1090d0),'img/s %.0f'%(HZ*((a.w('shown')-h)&0xffff)/dv),'pasos/s %.0f'%(HZ*((a.w('steps')-s)&0xffff)/dv),'parada max',mx,'nsl',a.w('nsl'),'sdst',list(a.rd(S['sdst'],4)),'err',[a.l_(S['errbase']+4*k) for k in(0,1)])
