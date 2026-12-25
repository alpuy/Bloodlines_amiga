# estable.py zona...: cuantos cuadros dura cada imagen y cuantos pasos avanza, andando (MEDIO=1 para 25/30 fijas)
import sys,os,collections;ZS=list(map(int,sys.argv[1:]));sys.argv=['x','L','1','0','100','r']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
a=Amiga(fast=True);snap=am_menu(a)
for z in ZS:
    am_run(a,snap,z);h=a.w('shown');v0=a.w('vblcnt');lv=a.w('cuando');s0=a.w('steps');D=collections.Counter();E=[];e0=(a.w(a.gb+0x10fb2a),a.w(a.gb+0x109002),a.w(a.gb+0x1090d0),a.b('medio'))
    for i in range(360):
        key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run()
        if (a.w(a.gb+0x10fb2a),a.w(a.gb+0x109002),a.w(a.gb+0x1090d0),a.b('medio'))!=e0:break
        n=a.w('shown');v=a.w('vblcnt')
        c=a.w('cuando')
        if c!=lv:
            q=(c-lv)&0xffff;D[q]+=1;lv=c
            if q!=2:E.append((i,q,a.w('reten')))
    dv=(v-v0)&0xffff;t=sum(D.values());print('%2d'%z,'img/s %.1f'%(HZ*t/dv),'pasos/s %.1f'%(HZ*((a.w('steps')-s0)&0xffff)/dv),'dos cuadros %.1f%%'%(100*D[2]/t),'duraciones',dict(sorted(D.items())),'retardo',a.w('reten'),'desc',a.w('dropped'),'crash',a.w('crashvec'),'cuadros',i+1,'tropiezos',E[:12] if os.environ.get('V') else '',flush=True)
