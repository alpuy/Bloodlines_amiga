# veloc.py zona...: imagenes y pasos por segundo andando a la derecha (UAE=opcion=valor,... ; FAST=0 sin memoria fast)
import sys,os;ZS=list(map(int,sys.argv[1:]));sys.argv=['x','L','1','0','100','r']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
a=Amiga(fast=os.environ.get('FAST','1')=='1',**{k:v.encode() for k,v in (x.split('=') for x in os.environ.get('UAE','').split(',') if x)});snap=am_menu(a)
for z in ZS:
    am_run(a,snap,z);s0,v0,h0,d0=a.w('steps'),a.w('vblcnt'),a.w('shown'),a.w('dropped')
    for i in range(90):key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run()
    dv=(a.w('vblcnt')-v0)&0xffff
    print('%2d img %5.1f pasos %5.1f desc %d crash %d'%(z,60*((a.w('shown')-h0)&0xffff)/dv,60*((a.w('steps')-s0)&0xffff)/dv,a.w('dropped')-d0,a.w('crashvec')),flush=True)
