# compare.py desde hasta paso [pasos] [derecha]: imagen lado a lado Mega Drive | A1200 y velocidad
import sys;from port import *
from PIL import Image,ImageDraw
Z=list(map(int,sys.argv[2].split())) if sys.argv[1]=='L' else list(range(*map(int,sys.argv[1:4])));T=[int(t) for t in (sys.argv[4] if len(sys.argv)>4 else '100').split(',')];mov=len(sys.argv)>5 and sys.argv[5]=='r'
FAST=os.environ.get('FAST')=='1';OX,OY=int(os.environ.get('OX',20)),int(os.environ.get('OY',34 if os.environ.get('HZ','50')=='50' else 9))
from lr import START,RIGHT,B as BB
walk=lambda t:mov and (t//40)%4!=3
def md_state():
    c=Core(GX,B);c.load(B+'/game.bin');n=c.l.retro_serialize_size();buf=C.create_string_buffer(n)
    for f in range(790):c.keys={START} if f>300 and f%60<4 else set();c.want=False;c.run()
    c.l.retro_serialize(buf,n);return c,buf,n
def key(a,k,on):a.wr(a.syms['keymap']+k,bytes([255*bool(on)]))
def am_menu(a):
    load(a)
    for f in range(4000):
        key(a,0x44,f%60<6 and f>200);a.want=False;a.run()
        if a.w(a.gb+0x109002)==4 and a.w(a.gb+0x109004)>=2:break
    else:raise SystemExit('no llega al menu')
    key(a,0x44,0);return a.save()
def md_run(c,buf,n,ar):
    rw=lambda q:struct.unpack('<H',c.mem('work_ram',2,q))[0];c.l.retro_unserialize(buf,n);t0=None;out={}
    for f in range(1500+max(T)):
        if rw(0x9002)!=9:c.poke('work_ram',struct.pack('<H',ar),0xfb2a)
        if t0 is None and rw(0x9002)==9 and rw(0x90d0)>=4:t0=rw(0x9000)
        t=None if t0 is None else (rw(0x9000)-t0)&0xffff
        c.keys=({START} if f%60<4 else set()) if t is None else ({RIGHT} if walk(t) else set())
        c.want=t is not None and t in T and t not in out;c.run()
        if c.want:out[t]=Image.fromarray(c.frame).copy()
        if len(out)==len(T):break
    return out
def am_run(a,snap,ar):
    a.restore(snap);t0=None;out={};info=[]
    for f in range(4000+4*max(T)):
        if a.w(a.gb+0x109002)!=9:a.ww(a.gb+0x10fb2a,ar)
        if t0 is None and a.w(a.gb+0x109002)==9 and a.w(a.gb+0x1090d0)>=4:t0=a.w(a.gb+0x109000);s0=a.w('shown');v0=a.w('vblcnt');tp=0
        t=None if t0 is None else (a.w(a.gb+0x109000)-t0)&0xffff
        key(a,0x44,t is None and f%60<6);key(a,0x4e,t is not None and walk(t))
        w=[x for x in T if t is not None and t>=x+2 and x not in out];a.want=bool(w);a.run()
        if a.w('crashvec'):info.append('CRASH %x pc %x'%(a.w('crashvec'),a.l_('crashpc')));break
        if w:out[w[0]]=Image.fromarray(a.frame).copy();v=max(1,(a.w('vblcnt')-v0)&0xffff);info.append('log %.0f img %.1f'%(HZ*(t-tp)/v,HZ*((a.w('shown')-s0)&0xffff)/v));tp=t;s0=a.w('shown');v0=a.w('vblcnt')
        if len(out)==len(T):break
    return out,info
if __name__=='__main__':
    c,buf,n=md_state();a=Amiga(fast=FAST);snap=am_menu(a)
    for ar in Z:
        g=md_run(c,buf,n,ar);h,info=am_run(a,snap,ar);W=Image.new('RGB',(640,224*len(T)));D=[]
        for i,t in enumerate(T):
            if t in g:W.paste(g[t].resize((320,224)),(0,224*i))
            if t in h:W.paste(h[t].crop((OX,OY,OX+320,OY+224)),(320,224*i))
            q=np.asarray(W,dtype=int)[224*i:224*i+224];d=np.abs(q[:,:320]-q[:,320:]).max(2);D.append('%.0f%%'%(100*(d>48).mean()))
        ImageDraw.Draw(W).text((2,100),str(ar),fill=(255,255,0));W.save(SH+'/c%02d.png'%ar)
        print(ar,'dif',D,info,'desc',a.w('dropped'),flush=True)
