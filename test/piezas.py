# piezas.py zona...: BOBs por imagen y cuantos quedarian al unir los contiguos en figuras de tamano limitado
import sys,os,collections;ZS=list(map(int,sys.argv[1:]));sys.argv=['x','L','1','0','100','r']
exec(open(os.path.dirname(os.path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
a=Amiga(fast=True);snap=am_menu(a);N=20
for z in ZS:
    am_run(a,snap,z);area=a.w(a.gb+0x10fb2a);seen=collections.Counter();F=[];lf=-1;tw=0
    for i in range(150):
        key(a,0x4e,walk(a.w(a.gb+0x109000)));a.want=False;a.run();f=a.w('frame')
        if f==lf:continue
        lf=f;n=min(160,a.w('nsl'));d=a.rd(a.syms['sl'],n*N) if n else b''
        L=[struct.unpack('>hhhhHB',d[k*N:k*N+11]) for k in range(n)];F.append(L)
    n=len(F) or 1;r=[];w=lambda s:((s[5]&3)+1)*8;h=lambda s:((s[5]>>2&3)+1)*8;co=lambda W,H:((W+15)//16+1)*H
    base=sum(co(w(s),h(s)) for L in F for s in L)
    for MW,MH in((32,32),(32,64),(64,64)):
        g=0;px=0;U=set();mu=0
        for L in F:
            k=0
            while k<len(L):
                x0,y0=L[k][:2];x1,y1=x0+w(L[k]),y0+h(L[k]);c=co(x1-x0,y1-y0);m=k+1
                while m<len(L) and (L[m][4]>>13)==(L[k][4]>>13) and L[m][2:4]==L[k][2:4]:
                    s=L[m];X0,Y0,X1,Y1=min(x0,s[0]),min(y0,s[1]),max(x1,s[0]+w(s)),max(y1,s[1]+h(s))
                    if X1-X0>MW or Y1-Y0>MH:break
                    c2=co(X1-X0,Y1-Y0)
                    if c2>c+co(w(s),h(s))+16:break
                    x0,y0,x1,y1,c=X0,Y0,X1,Y1,c2;m+=1
                if m>k+1:mu+=1;U.add(tuple((s[0]-L[k][0],s[1]-L[k][1],s[4],s[5]) for s in L[k:m]))
                g+=1;px+=c;k=m
        r.append('%dx%d: %.1f piezas %.0f palabras (figuras %d de %d usos)'%(MW,MH,g/n,px/n,len(U),mu))
    print('zona %2d hoy %.1f piezas %.0f palabras | '%(z,sum(map(len,F))/n,base/n)+' | '.join(r),flush=True)
