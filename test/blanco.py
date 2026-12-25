# blanco.py zona: busca basura blanca (dibujos mal recortados) en N cuadros seguidos andando
import sys,os;ZN=int(sys.argv[1]);sys.argv=['x','L','1','0','100','r']
exec(open('test/compare.py').read().replace('__file__',repr(os.path.abspath('test/compare.py'))).split("if __name")[0])
a=Amiga(fast=True);snap=am_menu(a);am_run(a,snap,ZN);R=[];worst=(0,None,0);N=int(os.environ.get('N','420'))
for i in range(N):
    st=a.w(a.gb+0x109000);key(a,0x4e,walk(st));a.want=True;a.run()
    f=np.asarray(Image.fromarray(a.frame).convert('RGB').crop((OX,OY,OX+320,OY+224)),dtype=int)
    # bloques solidos: 6 pixeles blancos seguidos en vertical y horizontal
    w=(f[40:].min(2)>190);s=w[:-3,:-3]&w[3:,:-3]&w[:-3,3:]&w[3:,3:]&w[1:-2,1:-2]&w[2:-1,2:-1];n=int(s.sum())
    if n>worst[0]:worst=(n,Image.fromarray(a.frame).copy(),st)
    if n>3:R.append((i,st,n))
v=os.environ.get('V','x')
if worst[1]:worst[1].save(SH+'/bl_%s.png'%v)
print(v,'zona',ZN,'cuadros con bloques blancos',len(R),'de',N,'peor',worst[0],'paso',worst[2],R[:12])
