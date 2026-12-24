# intro.py c1,c2,...: compara intro y menus (sin tocar nada; con s pulsa START) por estado (9002,9004) y reloj 9000
import sys;from port import *;from PIL import Image
OY_=34 if os.environ.get('HZ','50')=='50' else 9
T=[int(x) for x in sys.argv[1].split(',')];FAST=os.environ.get('FAST','1')=='1'
c=Core(GX,B);c.load(B+'/game.bin');rw=lambda q:struct.unpack('<H',c.mem('work_ram',2,q))[0];md={}
for f in range(max(T)+400):
    n=rw(0x9000);c.want=n+1 in T and n+1 not in md;c.run()
    if c.want:md[n+1]=(Image.fromarray(c.frame).copy(),rw(0x9002),rw(0x9004))
a=Amiga(fast=FAST);load(a);am={}
g=a.gb+0x100000
for f in range(max(T)*3):
    n=a.w(g+0x9000);w=[t for t in T if n>=t+2 and t not in am];a.want=bool(w);a.run()
    if w:am[w[0]]=(Image.fromarray(a.frame).copy(),a.w(g+0x9002),a.w(g+0x9004))
    if len(am)==len(T):break
W=Image.new('RGB',(1280,226*((len(T)+1)//2)))
for i,t in enumerate(T):
    x=(i&1)*640;y=i//2*226
    if t in md:W.paste(md[t][0].resize((320,224)),(x,y))
    if t in am:W.paste(am[t][0].crop((20,OY_,340,OY_+224)),(x+320,y))
    print(t,md.get(t,(0,))[1:],am.get(t,(0,))[1:])
W.save(SH+'/intro.png')
