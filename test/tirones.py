# tirones.py presupuesto zona...: imagenes/s y reparto de la duracion de cada imagen (en cuadros de pantalla)
import sys,os,collections;PR=int(sys.argv[1]);ZS=list(map(int,sys.argv[2:]));sys.argv=['x','L','1','0','100','r']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
a=Amiga(fast=True);snap=am_menu(a)
for z in ZS:
    am_run(a,snap,z);[a.ww(k,v) for k,v in(('presu',PR),('maxcel',0)) if k in a.syms];s0,v0,h0=a.w('steps'),a.w('vblcnt'),a.w('shown');H=collections.Counter();lv,lh=v0,h0
    for i in range(int(os.environ.get('N','240'))):
        key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run();h,v=a.w('shown'),a.w('vblcnt')
        if h!=lh:H[(v-lv)&0xffff]+=1;lh,lv=h,v
    dv=(a.w('vblcnt')-v0)&0xffff
    print('pres %5d zona %2d img %5.1f pasos %5.1f max %s'%(PR,z,HZ*((a.w('shown')-h0)&0xffff)/dv,HZ*((a.w('steps')-s0)&0xffff)/dv,a.w('maxcel') if 'maxcel' in a.syms else ''),dict(sorted(H.items())),'crash',a.b('crashvec'),flush=True)
