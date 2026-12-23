# Desensamblado del driver Z80 (requiere z80dis)
import os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build');B=os.path.join(B,'')
import sys
from z80dis import z80
d=open(B+'z80.bin','rb').read()
import re
def ins(a):
    x=z80.decode(d[a:a+4]+b'\0\0\0\0',a);return x.len,z80.disasm(x)
def trace(st):
    seen={};w=list(st)
    while w:
        a=w.pop()
        while a<0x1e00 and a not in seen:
            try:n,t=ins(a)
            except Exception as e:break
            if not n:break
            seen[a]=(n,t)
            m=re.match(r'(JP|JR|CALL|DJNZ)\s+(?:(NZ|Z|NC|C|PO|PE|P|M),\s*)?0x([0-9a-fA-F]+)$',t,re.I)
            if m:
                w.append(int(m[3],16))
                if m[1].upper() in('JP','JR') and not m[2]:break
            elif re.match(r'(JP|JR) *\(|JP (HL|IX|IY)|RET$|RETI|RETN',t,re.I):break
            elif re.match('RST',t,re.I):w.append(int(re.search('0x([0-9a-f]+)',t,re.I)[1],16))
            a+=n
    return seen
