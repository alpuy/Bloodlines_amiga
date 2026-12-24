# prio.py "zonas" [pasos] [semilla]: juega al azar (con el truco) y compara cada muestra con un VDP por software
# que dibuja a partir del estado del propio juego; cuenta los pixeles donde se ve la capa equivocada
import sys;ARG=sys.argv[1:];sys.argv=['x','L','1','0','100']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
import random,collections
ROM=open(B+'/game.bin','rb').read();L8=np.array([0,2,4,6,9,11,13,15])*17
def rapida(a):                       # memoria fast del emulador sin pasar byte a byte
    mb=(C.c_void_p*65536).from_address(a.base+a.sy['mem_banks']);p=mb[a.gb>>16];x=C.CFUNCTYPE(C.c_void_p,C.c_uint32)((C.c_void_p*8).from_address(p)[6]);lento=a.rd
    a.rd=lambda q,n:C.string_at(x(q),n) if q>=0x200000 else lento(q,n);assert a.rd(a.gb,64)==lento(a.gb,64)
def estado(a):
    Y=a.syms;r=struct.unpack('>32H',a.rd(Y['regs'],64));e0=Y['ev'];n=a.l_('evend')-e0
    ev=[struct.unpack('>3H',x) for x in (lambda d:[d[i:i+6] for i in range(0,len(d)-5,6)])(a.rd(e0,n))] if 0<n<8000 else []
    return dict(r=[x&255 for x in r],c=a.rd(Y['cram'],128),v=a.rd(Y['vsram'],8),ram=a.rd(Y['vram'],65536),tb=a.rd(Y['tbase'],8192),ev=ev,vr=Y['vram'],rom=Y['rom0'],gr=Y['gram'],a=a)
def tiles(s):
    ram=bytearray(s['ram']);tb=struct.unpack('>2048I',s['tb'])
    for t,b in enumerate(tb):
        if b==s['vr']:continue
        src=b+t*32
        for base in(s['rom'],0):
            o=(src-base)&0xffffffff
            if o+32<=len(ROM):ram[t*32:t*32+32]=ROM[o:o+32];break
        else:
            if t<1536:ram[t*32:t*32+32]=s['a'].rd(src,32)
    p=np.frombuffer(bytes(ram),np.uint8);T=np.stack([p>>4,p&15],1).reshape(2048,8,8);return bytes(s['ram']),T
def col(c):
    c=np.asarray(c);return np.stack([L8[c>>1&7],L8[c>>5&7],L8[c>>9&7]],-1)
def capas(s):
    ram,T=tiles(s);r=list(s['r']);W=np.frombuffer(ram,'>u2').astype(int);cr=list(struct.unpack('>64H',s['c']));vs=list(struct.unpack('>4H',s['v']))
    h40=r[12]&1;off=0 if h40 else 32;w=320 if h40 else 256;cw=[32,64,64,128][r[16]&3];ch=[32,64,64,128][r[16]>>4&3]
    idx=np.zeros((3,224,320),int);pri=np.zeros((3,224,320),bool);pal=np.zeros((224,64),int);bg=np.zeros(224,int)
    X=np.arange(w);ev=sorted(s['ev'],key=lambda e:e[0]);k=0;r5=np.zeros(224,int);sh=np.zeros(224,bool)
    for y in range(224):
        while k<len(ev) and ev[k][0]<y:
            _,q,v=ev[k];k+=1
            if q<64:cr[q]=v
            elif q in(0x40,0x41):vs[q-0x40]=v
            elif 0x80<=q<0x98:r[q-0x80]=v&255
        pal[y]=cr;bg[y]=r[7]&63;r5[y]=r[5];sh[y]=bool(r[12]&8)
        hb=((r[13]&63)<<10)//2;m=r[11]&3;hl=0 if m==0 else (y&~7)*2 if m==2 else y*2
        for P in(0,1):
            wy=(r[18]&31)*8;win=P==0 and ((y>=wy) if r[18]&0x80 else (y<wy))
            if win:nb=((r[3]&(0x3c if h40 else 0x3e))<<10)//2;ww=64 if h40 else 32;xx=X;yy=y
            else:
                nb=(((r[2]&0x38)<<10) if P==0 else ((r[4]&7)<<13))//2;ww=cw;xx=(X-W[hb+hl+P])%(cw*8);yy=(y+vs[P])%(ch*8)
            e=W[(nb+(yy>>3)*ww+(xx>>3))%32768];fy=np.where(e&0x1000,7-(yy&7),yy&7);fx=np.where(e&0x800,7-(xx&7),xx&7)
            p=T[e&2047,fy,fx];idx[P,y,off:off+w]=np.where(p>0,(e>>13&3)*16+p,0);pri[P,y,off:off+w]=(e>>15)>0
    # sprites: el primero de la lista gana
    for sb in sorted(set(r5)):
        filas=r5==sb;b=((sb&0x7f)<<9)//2;i=0;hecho=np.zeros((224,320),bool)
        for _ in range(80):
            q=W[b+i*4:b+i*4+4];y0=(q[0]&1023)-128;x0=(q[3]&511)-128+off;hc=(q[1]>>8&3)+1;wc=(q[1]>>10&3)+1;at=q[2]
            if y0<224 and y0+hc*8>0 and x0<320 and x0+wc*8>0:
                t=(at&2047)+np.arange(wc*hc);g=T[t%2048].reshape(wc,hc*8,8).transpose(1,0,2).reshape(hc*8,wc*8)
                if at&0x800:g=g[:,::-1]
                if at&0x1000:g=g[::-1]
                ya,yb,xa,xb=max(0,y0),min(224,y0+hc*8),max(0,x0),min(320,x0+wc*8);g=g[ya-y0:yb-y0,xa-x0:xb-x0]
                z=(g>0)&~hecho[ya:yb,xa:xb]&filas[ya:yb,None];hecho[ya:yb,xa:xb]|=(g>0)
                idx[2,ya:yb,xa:xb][z]=((at>>13&3)*16+g)[z];pri[2,ya:yb,xa:xb][z]=at>>15&1
            i=q[1]&127
            if not i:break
    ops=sh[:,None]&(idx[2]>=62);idx[2][ops]=0          # operadores de luz: aparte
    ok=idx>0;gan=np.full((224,320),3);
    for p,P in((0,1),(0,0),(0,2),(1,1),(1,0),(1,2)):gan[ok[P]&(pri[P]==bool(p))]=P
    yy=np.arange(224)[:,None];C_=[col(pal[yy,idx[P]]) for P in(0,1,2)]+[np.broadcast_to(col(pal[np.arange(224),bg])[:,None],(224,320,3))]
    C_=np.stack(C_);fuera=np.zeros((224,320),bool)
    if off:fuera[:,:32]=fuera[:,288:]=True
    return C_,ok,pri,gan,ops|fuera|sh[:,None]
def dist_(p,q):return np.abs(p.astype(int)-q).max(-1)
def mira(s,im):
    C_,ok,pri,gan,no=capas(s);yy,xx=np.mgrid[:224,:320];real=C_[gan,yy,xx];d=dist_(im,real);mal=(d>40)&~no
    err=np.zeros((224,320),int)
    for P in(0,1,2,3):
        o=ok[P] if P<3 else np.ones((224,320),bool);dp=dist_(im,C_[P]);z=mal&o&(gan!=P)&(dp<=24)&(dp+24<d);err[z&(err==0)]=P+1
    return real,mal,gan,err
if __name__=='__main__':
    Z=[int(x) for x in ARG[0].split()];N=int(ARG[1]) if len(ARG)>1 else 600;SEM=int(ARG[2]) if len(ARG)>2 else 1
    a=Amiga(fast=True);sn=am_menu(a);G=a.gb;rapida(a);NOM='ABSf'
    for z in Z:
        random.seed(SEM*100+z);am_run(a,sn,z);a.wr(a.syms['truco'],b'\xff');hist=collections.deque(maxlen=7);tot=0;tipos=collections.Counter();peor=(0,);n=0;malos=[]
        for f in range(N):
            if f%20==0:
                for k,p in((0x4e,.65),(0x4f,.15),(0x4c,.2),(0x4d,.15),(0x32,.35),(0x31,.35)):key(a,k,random.random()<p)
            q=f%40;a.want=q==39;a.run()
            if q>=33:hist.append(estado(a))
            if q==39 and a.w(G+0x109002)==9 and a.w('regs')is not None:
                im=np.asarray(a.frame)[OY:OY+224,OX:OX+320].astype(int);R=min((mira(s,im) for s in list(hist)[::2]+list(hist)[1::2]),key=lambda R:R[1].sum())
                real,mal,gan,err=R;c=int((err>0).sum());n+=1;malos.append(int(mal.sum()))
                for i in range(4):
                    for j in range(4):
                        v=int(((gan==i)&(err==j+1)).sum())
                        if v>30:tipos[NOM[i]+'>'+NOM[j]]+=v
                tot+=c
                if c>peor[0]:peor=(c,f,real,im,err,a.w(G+0x10fb2a))
        print(z,'fallo de capa medio %.0f'%(tot/max(1,n)),'peor',peor[0],'paso',peor[1:2],'tipos (debe>sale)',dict(tipos.most_common(4)),'otros colores %.1f%%'%(100*np.median(malos)/71680),flush=True)
        if peor[0]>60:
            e=np.zeros((224,320,3),np.uint8);P=np.array([[0,0,0],[255,0,0],[0,255,0],[255,255,0],[0,0,255]],np.uint8);e=P[peor[4]]
            Image.fromarray(np.concatenate([peor[2].astype(np.uint8),peor[3].astype(np.uint8),e],1)).save(SH+'/prio%02d.png'%z)
