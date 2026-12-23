# empaqueta.py: comprime (LZ4) y monta el disquete y el ejecutable a partir de la imagen en bruto
# bruto = juego (1 MB) + motor + reubicacion + cargador + bootblock + 6 longs: tamanos de cada parte y fin de la BSS
import struct,os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
def lz4(s):
    """formato de bloque LZ4; usa la biblioteca lz4 si esta instalada"""
    try:
        import lz4.block as l;return l.compress(s,mode='high_compression',compression=12,store_size=False)
    except ImportError:pass
    n=len(s);o=bytearray();last={};prev=[-1]*n;i=a=0
    def ext(v):
        while v>=255:o.append(255);v-=255
        o.append(v)
    def ins(p):
        k=s[p:p+4];prev[p]=last.get(k,-1);last[k]=p
    def best(p):
        q=last.get(s[p:p+4],-1);L=3;D=0;c=0;m=n-5-p
        while q>=0 and p-q<65536 and c<48:
            if L<m and s[q+L]==s[p+L] and s[q:q+L]==s[p:p+L]:
                k=L+1
                while k+16<=m and s[q+k:q+k+16]==s[p+k:p+k+16]:k+=16
                while k<m and s[q+k]==s[p+k]:k+=1
                L=k;D=p-q
            q=prev[q];c+=1
        return L,D
    while i<n-12:
        L,D=best(i);ins(i)
        if not D:i+=1;continue
        if L<64 and i+1<n-12:
            L2,D2=best(i+1)
            if L2>L+1:i+=1;continue
        lit=i-a;o.append(min(lit,15)<<4|min(L-4,15))
        if lit>=15:ext(lit-15)
        o+=s[a:i];o+=struct.pack('<H',D)
        if L-4>=15:ext(L-19)
        for p in range(i+1,min(i+L,n-12)):ins(p)
        i+=L;a=i
    lit=n-a;o.append(min(lit,15)<<4)
    if lit>=15:ext(lit-15)
    o+=s[a:];return bytes(o)
def monta(raw):
    """devuelve (adf, ejecutable)"""
    t=struct.unpack('>6I',raw[-24:]);p=0;P=[]
    for n in t[:5]:P.append(raw[p:p+n]);p+=n
    prog,port,rel,ld,boot=P;c1,c2=lz4(prog),lz4(port);im=bytearray(ld);h=[len(im)];im+=c1;h.append(len(im));im+=c2;h.append(len(im));im+=rel;im+=b'\0'*(-len(im)%4)
    struct.pack_into('>6I',im,4,*h,len(im),len(port),t[5]);assert len(im)<=0x200000-0x122000-len(port)-256,('no cabe en memoria',len(im))
    b=bytearray(boot);struct.pack_into('>I',b,16,len(im));from mkadf import adf
    w=len(im)//4;return adf(bytes(b),bytes(im)),struct.pack('>8I',0x3f3,0,1,0,0,w,0x3e9,w)+bytes(im)+struct.pack('>I',0x3f2)
if __name__=='__main__':
    a,e=monta(open(sys.argv[1],'rb').read());open(sys.argv[2],'wb').write(a);open(sys.argv[3],'wb').write(e);print('imagen',len(e),'libre en el disquete',901120-1024-len(e))
