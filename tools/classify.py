# Clasifica las referencias a RAM que quedan fuera de la traza -> cls.pkl
import os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build');B=os.path.join(B,'')
import pickle,struct,re,collections
from capstone import *
r=open(B+'game.bin','rb').read()
seen,_=pickle.load(open(B+'tr.pkl','rb'))
md=Cs(CS_ARCH_M68K,CS_MODE_BIG_ENDIAN|CS_MODE_M68K_000)
own={}
for a,(s,m,o) in seen.items():
    for k in range(a,a+s): own[k]=a
L=lambda a:struct.unpack_from('>I',r,a)[0]
def dec(a):
    l=list(md.disasm(r[a:a+10],a,1));return l[0] if l and not l[0].mnemonic.startswith('dc') else None
cat=collections.Counter();left=[];cand={}
for a in range(0x200,len(r)-3,2):
    v=L(a)
    if v>>16 not in(0xff,0xffff) : continue
    if v>>16==0xffff and not(0x4000<=v&0xffff<0x4200 and a>0xeb000): continue
    if a in own:
        if own[a]!=a: cat['traced']+=1
        else: cat['trbad']+=1;left.append(a)
        continue
    ok=None
    for d in(2,4,6,8):
        i=dec(a-d)
        if i and i.size>=d+4 and re.search(r'\$(ff|ffff)%04x'%(v&0xffff),i.op_str) and i.size in(d+4,d+8,d+6): ok=i;break
    if ok: cat['decod']+=1;cand[a]=(ok.address,ok.mnemonic,ok.op_str)
    else: cat['none']+=1;left.append(a)
print(cat);pickle.dump((cand,left),open(B+'cls.pkl','wb'))
