# Crea un parche BPS desde la ROM: mkbps.py destino parche desplazamiento
import zlib,struct,sys
import os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build');B=os.path.join(B,'')
src=open(B+'game.bin','rb').read();dst=open(B+sys.argv[1],'rb').read()
OFF=int(sys.argv[3])          # donde empieza el programa dentro del destino
def num(n):
    o=bytearray()
    while 1:
        x=n&127;n>>=7
        if not n:o.append(x|128);return bytes(o)
        o.append(x);n-=1
out=bytearray(b'BPS1'+num(len(src))+num(len(dst))+num(0));sp=0;i=0;lit=bytearray();rawn=0
def flush():
    global lit,rawn
    if lit:out.extend(num((len(lit)-1)<<2|1)+lit);rawn+=len(lit);lit=bytearray()
while i<len(dst):
    j=i-OFF;n=0
    if 0<=j<len(src):
        while i+n<len(dst) and j+n<len(src) and dst[i+n]==src[j+n]:n+=1
    if n>=6:
        flush();out+=num((n-1)<<2|2)+num(abs(j-sp)<<1|(j<sp));sp=j+n;i+=n;continue
    n=0
    while i and i+n<len(dst) and dst[i+n]==dst[i-1]:n+=1
    if n>=16:                      # relleno: TargetCopy solapado
        flush();out+=num((n-1)<<2|3)+num(abs(i-1-tp)<<1|(i-1<tp)) if (tp:=globals().get('TP',0))is not None else b'';TP=i-1+n;i+=n;continue
    lit.append(dst[i]);i+=1
flush();out+=struct.pack('<II',zlib.crc32(src),zlib.crc32(dst));out+=struct.pack('<I',zlib.crc32(out))
open(os.path.join(B,sys.argv[2]),'wb').write(out);print('bps',len(out),'literales',rawn)
