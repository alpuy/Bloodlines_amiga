# desensamblado lineal de la ROM: disr.py ini fin [ini fin...]
import sys,os
from capstone import *
r=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build','game.bin'),'rb').read()
md=Cs(CS_ARCH_M68K,CS_MODE_BIG_ENDIAN|CS_MODE_M68K_000)
for i in range(1,len(sys.argv),2):
    a,e=int(sys.argv[i],16),int(sys.argv[i+1],16);print('--- %x'%a)
    while a<e:
        l=list(md.disasm(r[a:a+10],a,1))
        if not l:print('%05x dc.w %02x%02x'%(a,r[a],r[a+1]));a+=2;continue
        print('%05x %-9s %s'%(a,l[0].mnemonic,l[0].op_str));a+=l[0].size
