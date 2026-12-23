# por zona: colores visibles por plano, paletas, transparencia, sprites (muestreo en varios cuadros)
import sys,struct,os,collections;from lr import *
import numpy as np
H=os.path.dirname(os.path.abspath(__file__))+'/..';B=H+'/build';GX=H+'/emu/Genesis-Plus-GX/genesis_plus_gx_libretro.so'
lo,hi,st=map(int,sys.argv[1:4])
c=Core(GX,B);c.load(B+'/game.bin')
rw=lambda a:struct.unpack('<H',c.mem('work_ram',2,a&0xffff))[0]
n=c.l.retro_serialize_size();buf=C.create_string_buffer(n)
for f in range(790):
    c.keys={START} if f>300 and f%60<4 else set();c.want=False;c.run()
c.l.retro_serialize(buf,n)
def analyse():
    r=c.mem('reg',32);v=np.frombuffer(c.mem('vram',65536),'<u2');vs=np.frombuffer(c.mem('vsram',80),'<u2')
    pat=np.stack([(v>>12)&15,(v>>8)&15,(v>>4)&15,v&15],1).reshape(-1,64)   # tiles 8x8
    line=r[11]&3;hb=(r[13]&63)<<9;o={}
    for p,base in((0,(r[2]&0x38)<<9),(1,(r[4]&7)<<12)):
        ys=np.arange(224);k=ys*2 if line==3 else(ys//8*16 if line==2 else ys*0)
        Hs=v[hb+k+p].astype(int)&1023
        xx=(np.arange(320)[None,:]-Hs[:,None])&511
        if r[11]&4: V=vs[(np.arange(320)//16)*2+p].astype(int)[None,:]
        else: V=np.full((1,320),int(vs[p]))
        yy=(ys[:,None]+V)&511
        e=v[base+(yy>>3)*64+(xx>>3)];t=e&0x7ff
        fx=np.where(e&0x800,7-(xx&7),xx&7);fy=np.where(e&0x1000,7-(yy&7),yy&7)
        px=pat[t,fy*8+fx];pl=(e>>13)&3;o['AB'[p]]=(px,pl,e>>15,Hs)
    sa=(r[5]&0x7f)<<8;i=0;s=[]
    for _ in range(80):
        e=v[sa+i*4:sa+i*4+4]
        s.append((int(e[0]&1023)-128,int(e[3]&1023)-128,(int(e[1])>>10&3)+1,(int(e[1])>>8&3)+1,int(e[2])>>13&3,int(e[2])>>15,int(e[2])));i=int(e[1])&127
        if not i:break
    return r,o,s
for ar in range(lo,hi,st):
    c.l.retro_unserialize(buf,n);t0=None;ac=collections.Counter();res=[]
    for f in range(1500):
        if rw(0x9002)!=9:c.poke('work_ram',struct.pack('<H',ar),0xfb2a)
        pl=rw(0x9002)==9 and rw(0x90d0)>=4
        if pl and t0 is None:t0=f
        c.keys=({START} if f%60<4 else set()) if t0 is None else ({RIGHT} if (f//40)%4 else set())|({B_} if f%50<8 else set()) if False else (({START} if f%60<4 else set()) if t0 is None else ({RIGHT} if (f//40)%4!=3 else set()))
        c.run()
        if t0 is not None and (f-t0)%30==20:
            r,o,s=analyse();x={}
            for k in'AB':
                px,p,pr,Hs=o[k];m=px>0;cu=np.unique((p*16+px)[m]);x[k]=(len(cu),sorted(set((cu>>4).tolist())),1-m.mean(),len(np.unique(Hs)))
            A=o['A'][0]>0;cells=A.reshape(28,8,40,8).sum((1,3))  # aprox celdas
            vis=[q for q in s if -32<q[0]<224 and -32<q[1]<320 and q[1]>-128]
            on=[q for q in vis if q[0]+q[3]*8>0 and q[0]<224 and q[1]+q[2]*8>0 and q[1]<320]
            res.append((x['A'],x['B'],len(on),sum(q[2]*q[3] for q in on),sorted({q[4] for q in on}),(o['B'][0][(~A)]>0).mean() if (~A).any() else 0,r[12],r[0]>>4&1,r[11],r[18]))
        if t0 is not None and f-t0>=300:break
    if not res:print(ar,'no llega');continue
    mx=max(res,key=lambda q:q[0][0]+q[1][0])
    print(ar,'A col %d-%d pal %s transp %.0f%%..%.0f%% runs %d'%(min(q[0][0] for q in res),max(q[0][0] for q in res),mx[0][1],100*min(q[0][2] for q in res),100*max(q[0][2] for q in res),max(q[0][3] for q in res)),
     '| B col %d-%d pal %s runs %d'%(min(q[1][0] for q in res),max(q[1][0] for q in res),mx[1][1],max(q[1][3] for q in res)),
     '| spr med %.0f max %d tiles med %.0f max %d pal %s'%(np.mean([q[2] for q in res]),max(q[2] for q in res),np.mean([q[3] for q in res]),max(q[3] for q in res),sorted(set(sum([q[4] for q in res],[])))),
     '| r12 %02x hint %d r11 %02x win %02x'%(mx[6],mx[7],mx[8],mx[9]),flush=True)
