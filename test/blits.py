# blits.py zona...: ranuras de chip por imagen que pide el blitter, por tipo (hay unas 45 mil libres por cuadro)
import sys,os;ZS=list(map(int,sys.argv[1:]));sys.argv=['x','L','1','0','100','r']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
a=Amiga(fast=True,**{k:v.encode() for k,v in (x.split('=') for x in os.environ.get('UAE','puae_cpu_model=68030,puae_cpu_multiplier=8').split(',') if x)});snap=am_menu(a);S=a.syms
for z in ZS:
    am_run(a,snap,z);Q=a.l_('bq');E=a.l_('bq_lim');N=(E-Q)//36;TT={};M=0;pw=(a.l_('bq_wr')-Q)//36;f0=a.w('frame');s0=a.w('shown');v0=a.w('vblcnt')
    for i in range(60):
        key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run();w=(a.l_('bq_wr')-Q)//36
        while pw!=w:
            n=a.rd(Q+pw*36,36);con,=struct.unpack('>I',n[:4]);sz,seg=struct.unpack('>HH',n[32:36]);c=(sz>>6 or 1024)*(sz&63 or 64)
            ch=bin(con>>24&15).count('1');k={0x9f0:'rest',0xfca:'dib_BC',0xbfa:'marca',0xb0a:'borra'}.get(con>>16&0xfff,'?%x'%(con>>16&0xfff))
            if k=='rest' and c>2500:k='rest_gr'
            t=TT.setdefault(k,[0,0]);t[0]+=1;t[1]+=c*ch;pw=(pw+1)%N
    M=max(1,(a.w('frame')-f0)&0xffff);tot=sum(t[1] for t in TT.values())
    print('%2d img/s %4.1f total %5.1f mil/img |'%(z,60*((a.w('shown')-s0)&0xffff)/((a.w('vblcnt')-v0)&0xffff),tot/M/1000),' '.join('%s %.0f x %.1fk'%(k,t[0]/M,t[1]/M/1000) for k,t in sorted(TT.items())),flush=True)
