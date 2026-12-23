# mkadf.py boot.bin salida.adf [datos]: disquete autoarrancable (bootblock con suma) + datos desde el bloque 2
import sys,struct
def adf(boot,data=b''):
    b=bytearray(boot.ljust(1024,b'\0'));assert len(boot)<=1024;b[4:8]=b'\0'*4;s=0
    for (v,) in struct.iter_unpack('>I',b):
        s+=v
        if s>0xffffffff:s=(s&0xffffffff)+1
    b[4:8]=struct.pack('>I',s^0xffffffff);d=bytes(b)+data;assert len(d)<=901120,('no cabe',len(d));return d.ljust(901120,b'\0')
if __name__=='__main__':
    open(sys.argv[2],'wb').write(adf(open(sys.argv[1],'rb').read(),open(sys.argv[3],'rb').read() if len(sys.argv)>3 else b''))
