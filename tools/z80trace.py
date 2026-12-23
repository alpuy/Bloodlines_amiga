# Traza del driver Z80 con sus tablas de saltos
import sys,re
import z80dec as z80d
d=z80d.d
tabs={}
def full():
    st=[0,0x300,0x55f]
    while 1:
        s=z80d.trace_t(st,tabs);n=len(st)
        for a,(l,t) in list(s.items()):
            if t.upper().replace(' ','') in('CALL0X0528',) and a not in tabs:
                k=a+3;lo=0x10000;q=[]
                while k<lo and k<0x1e00:
                    w=d[k]|d[k+1]<<8
                    if not 0x1<=w<0x1ef0:break
                    q.append(w);lo=min(lo,w) if w>k else lo;k+=2
                tabs[a]=q;st+=q
        if len(st)==n:return s
def trace_t(st,tabs):
    seen={};w=list(st)
    while w:
        a=w.pop()
        while a<0x1ef0 and a not in seen:
            n,t=z80d.ins(a)
            if not n:break
            seen[a]=(n,t)
            m=re.match(r'(JP|JR|CALL|DJNZ)\s+(?:(NZ|Z|NC|C|PO|PE|P|M),\s*)?0x([0-9a-fA-F]+)$',t,re.I)
            if m:
                if int(m[3],16)==0x528 and m[1].upper()=='CALL':w.append(0x528);break
                w.append(int(m[3],16))
                if m[1].upper() in('JP','JR') and not m[2]:break
            elif re.match(r'(JP|JR) *\(|JP (HL|IX|IY)|RET$|RETI|RETN',t,re.I):break
            elif re.match('RST',t,re.I):w.append(int(re.search('0x([0-9a-f]+)',t,re.I)[1],16))
            a+=n
    return seen
z80d.trace_t=trace_t
s=full()
