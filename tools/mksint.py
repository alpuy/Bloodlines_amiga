# tablas del sintetizador (matematicas del YM2612, nada del juego) -> build/sinttab.h
import math,os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build')
T=lambda t,n,v:'%s %s[%d]={%s};\n'%(t,n,len(v),','.join(map(str,v)))
s=T("static const s16",'sint_s4',[round(32767*math.sin((i+.5)*2*math.pi/1024)) for i in range(256)])      # un cuarto de onda: el resto lo hace sint_tabs
s+=T('static const u16','sint_a8',[round(8191*8*2**(-i/64)) for i in range(64)])
C=2*7670453/144/3/119.717                        # relojes de envolvente por paso (60 Hz)
avg=lambda r:0 if r<2 else min(8,(4+(r&3))*2**((r>>2)-11)/8)
s+=T('const u32','sint_dec',[min(1023*64*4,round(64*C*avg(r))) for r in range(64)])      # nivel en 1/64
s+=T('const u16','sint_att',[0 if r>=60 else min(65535,round(65536*math.exp(-C*avg(r)/16))) for r in range(64)])
open(os.path.join(B,'sinttab.h'),'w').write(s)
