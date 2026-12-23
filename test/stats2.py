# prioridades, HUD, animacion de tiles, sprites que tocan celdas prioritarias
import sys;exec(open(sys.path[0]+'/stats.py').read().split('for ar in range(lo')[0])
from PIL import Image
os.makedirs(B+'/shots',exist_ok=True)
for ar in range(lo,hi,st):
    c.l.retro_unserialize(buf,n);t0=None;R=[];pv=None;bobs=set();pn=None;c.want=True
    for f in range(1500):
        if rw(0x9002)!=9:c.poke('work_ram',struct.pack('<H',ar),0xfb2a)
        pl=rw(0x9002)==9 and rw(0x90d0)>=4
        if pl and t0 is None:t0=f
        c.keys=({START} if f%60<4 else set()) if t0 is None else ({RIGHT} if (f//40)%4!=3 else set())
        c.run()
        if t0 is None:continue
        if f-t0==100:c.shot(B+'/shots/md%02d.png'%ar,1)
        if f-t0>30 and (f-t0)%3==0:
            v=np.frombuffer(c.mem('vram',65536),'<u2').reshape(-1,16);r=c.mem('reg',32)
            r_,o,s=analyse()
            if (f-t0)%12==0:
                ah=(o['A'][2]>0);bh=(o['B'][2]>0);am=ah&(o['A'][0]>0);bm=bh&(o['B'][0]>0)
                sl=np.zeros((224,320),bool);shud=0;hi=0
                for y,x,w,h,p,pr,a in s:
                    if y+h*8<=0 or y>=224 or x+w*8<=0 or x>=320:continue
                    if y<32:shud+=1
                    if pr:hi+=1
                    else:sl[max(0,y):y+h*8,max(0,x):x+w*8]=1
                    bobs.add((bytes(v[(a&0x7ff):(a&0x7ff)+w*h].tobytes()),w,h,a>>11&3))
                R.append((ah.mean(),bh.mean(),(am&sl).sum()/64,(bm&sl).sum()/64,shud,hi,len([1 for q in s])))
    if not R:print(ar,'-');continue
    a=np.array(R);wb=0xb000>>1;v=np.frombuffer(c.mem('vram',65536),'<u2')
    w=v[wb:wb+4*64].reshape(4,64)[:,:40];pat=v.reshape(-1,16)
    op=np.mean([(pat[int(t)&0x7ff]!=0).mean() for t in w.ravel()])
    print(ar,'A hi %.0f%% B hi %.0f%% | Ahi∩Slo tiles med %.1f max %.1f | Bhi∩Slo %.1f max %.1f | spr en HUD med %.1f | spr hi %.1f | bobs distintos %d (tiles %d)'%(100*a[:,0].mean(),100*a[:,1].mean(),a[:,2].mean(),a[:,2].max(),a[:,3].mean(),a[:,3].max(),a[:,4].mean(),a[:,5].mean(),len(bobs),sum(b[1]*b[2] for b in bobs)),'| win pal',sorted(set((w.ravel()>>13&3).tolist())),'hi',sorted(set((w.ravel()>>15).tolist())),'op %.2f'%op,'r7 %02x'%c.mem('reg',32)[7],flush=True)
