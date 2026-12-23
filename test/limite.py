# limite.py zona...: por zona, ms por cuadro de sonido y juego, ms por imagen de dibujo (CPU) y accesos de blitter por imagen
import sys;ZS=list(map(int,sys.argv[1:]));sys.argv=['x','L','1','0','100','r']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
import bisect
OPT_=dict(x.split('=') for x in os.environ.get('UAE','').split(',') if x);a=Amiga(fast=True,**{k:v.encode() for k,v in OPT_.items()});snap=am_menu(a);S=a.syms
y=sorted((v,k) for k,v in S.items() if a.gb+0x122000<=v<a.gb+0x160000 and not k.startswith('.L'));A=[v for v,k in y]
SND={'opgen','opfb','mixv','synth','wave','level','env','per','snd120','params','pcm_play','pcm_stop','x_level6','sound_init','ymw'}
for z in ZS:
    am_run(a,snap,z);NB=1+max([0]+[int(k[4:]) for k in S if k.startswith('nada')])
    a.prof_on.value=1;a.want=False;a.run()
    a.prof[:]=0;s0,v0,h0=a.w('steps'),a.w('vblcnt'),a.w('shown');B_=[];ls=a.w('frame')
    for i in range(90):
        key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run()
        if a.w('frame')!=ls and not a.b('blt_run'):
            ls=a.w('frame');bk=a.b('back');w=0
            nb=len(a.rd(S['srn'],16 if S['ncr']-0 else 16))//8;bk=(bk-1)%NBUF if (NBUF:=int(os.environ.get('NBUF',2))) else 0
            for P in(0,1):
                n=a.l_(S['srn']+bk*8+P*4);p=a.l_(S['sr']+bk*8+P*4)
                for sz in struct.unpack('>%dH'%(n*4),a.rd(p,n*8))[2::4]:w+=((sz>>6)*(sz&63))*6
            B_.append(w)
    a.prof_on.value=0;ds,dv,dh=a.w('steps')-s0,a.w('vblcnt')-v0,a.w('shown')-h0;D=dict(son=0,juego=0,idle=0,dib=0);tot=0;a.prof[0]=0
    for i in np.nonzero(a.prof)[0]:
        p=int(i)*2;c=int(a.prof[i]);tot+=c
        if a.gb+0x404<=p<a.gb+0x47c:k='idle'
        elif p<a.gb+0x122000:k='juego'
        else:
            n=y[bisect.bisect(A,p)-1][1];k='son' if n in SND or n.startswith('L_') or n.startswith('pcm') else 'idle' if n=='x_idle' else 'juego' if n.startswith('vram') or n in('own','chg','ntw','ctrl_w','data_w','read_pad','x_pads') else 'dib'
        D[k]+=c
    m=1000/59.8*dv/tot
    print('%2d img/s %4.1f pasos %4.1f | sonido %4.1f juego %4.1f libre %4.1f ms/cuadro | dibujo %4.1f ms/imagen | blitter %5.1f mil accesos'%(z,60*dh/dv,60*ds/dv,D['son']*m/dv,D['juego']*m/dv,D['idle']*m/dv,D['dib']*m/max(1,dh),sum(B_)/max(1,len(B_))/1000),flush=True)
