# Traza recursiva del codigo 68000 de la ROM, siguiendo saltos y tablas de saltos -> tr.pkl
import os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build');B=os.path.join(B,'')
import sys,struct,re,collections,pickle
from capstone import *
r=open(B+'game.bin','rb').read()
md=Cs(CS_ARCH_M68K,CS_MODE_BIG_ENDIAN|CS_MODE_M68K_000)
W=lambda a:struct.unpack_from('>H',r,a)[0]
SW=lambda a:struct.unpack_from('>h',r,a)[0]
L=lambda a:struct.unpack_from('>I',r,a)[0]
seen={};ind=[];bad=[]
work=[0x208,0x47c,0x52a,0x200,0x204,0x206]
def dis(a):
    l=list(md.disasm(r[a:a+10],a,1)); return l[0] if l else None
def run():
  while work:
    a=work.pop()
    if a&1: bad.append(a);continue
    while a<len(r) and a not in seen:
        i=dis(a)
        if not i or i.mnemonic.startswith('dc'): bad.append(a);break
        seen[a]=(i.size,i.mnemonic,i.op_str);m=i.mnemonic.split('.')[0];o=i.op_str
        g=re.findall(r'\$([0-9a-f]+)',o)
        if (m in('bra','bsr') or (m[0]=='b' and m not in('btst','bset','bclr','bchg')) or m.startswith('db')):
            work.append(int(g[-1],16))
            if m=='bra':break
        elif m in('jmp','jsr'):
            if 'pc, ' in o:
                t=int(g[0],16);lo=1<<30;k=t;n=0
                while k<lo and n<400:
                    x=t+SW(k)
                    if x&1 or not 0x200<=x<len(r): break
                    if x>t: lo=min(lo,x)
                    work.append(x);k+=2;n+=1
                ind.append((a,m,o,n))
            elif '(' not in o or '(pc)' in o: 
                x=int(g[0],16)&0xffffff
                if x<len(r): work.append(x)
                else: ind.append((a,m,o,-1))
            else:
                ind.append((a,m,o,-1))
                q=r[a-4:a]                      # movea.l d(pc,dn.w),an ; jmp (an)
                if q[0]&0xf1==0x20 and q[1]==0x7b:
                    t=a-2+struct.unpack('b',q[3:4])[0];k=t;lo=1<<30
                    while k<lo and (L(k)==0 or 0x200<=L(k)<len(r) and not L(k)&1):
                        if L(k): work.append(L(k)); lo=min(lo,L(k)) if L(k)>t else lo
                        k+=4
                    print('tabla larga',hex(a),hex(t),(k-t)//4)
            if m=='jmp':break
        elif m in('rts','rte','rtr'):break
        a+=i.size
run()
pickle.dump((seen,ind),open(B+'tr.pkl','wb'))
print('insns',len(seen),'bad',len(bad),[hex(x) for x in bad[:30]])
for x in ind: 
    if x[3]<=0: print(hex(x[0]),x[1],x[2],x[3])

