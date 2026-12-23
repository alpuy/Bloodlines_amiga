# mini frontend libretro headless
import ctypes as C,subprocess,re,os,numpy as np
class GI(C.Structure):_fields_=[('path',C.c_char_p),('data',C.c_void_p),('size',C.c_size_t),('meta',C.c_char_p)]
class VAR(C.Structure):_fields_=[('key',C.c_char_p),('value',C.c_char_p)]
ENV=C.CFUNCTYPE(C.c_bool,C.c_uint,C.c_void_p);VID=C.CFUNCTYPE(None,C.c_void_p,C.c_uint,C.c_uint,C.c_size_t)
LOGF=C.CFUNCTYPE(None,C.c_int,C.c_char_p)
AUD=C.CFUNCTYPE(None,C.c_int16,C.c_int16);AUB=C.CFUNCTYPE(C.c_size_t,C.c_void_p,C.c_size_t);POL=C.CFUNCTYPE(None);INP=C.CFUNCTYPE(C.c_int16,C.c_uint,C.c_uint,C.c_uint,C.c_uint)
class Core:
    def __init__(s,so,sysdir,opts={},log=False):
        s.l=C.CDLL(so);s.fmt=0;s.frame=None;s.audio=[];s.keys=set();s.kb=set();s.opts=opts;s.sys=sysdir.encode();s.want=True;s.keep=False;s.log=log
        s.asked={};s.logs=[];s.lf=LOGF(lambda l,m:s.logs.append(m))
        s.cb=[ENV(s.env),VID(s.vid),AUD(lambda a,b:None),AUB(s.aub),POL(lambda:None),INP(s.inp)]
        for n,c in zip(['environment','video_refresh','audio_sample','audio_sample_batch','input_poll','input_state'],s.cb):getattr(s.l,'retro_set_'+n)(c)
        sy={}
        for ln in subprocess.run(['nm',so],capture_output=True,text=True).stdout.splitlines():
            p=ln.split()
            if len(p)==3 and p[2] not in sy: sy[p[2]]=int(p[0],16)
        s.sy=sy;s.base=C.cast(s.l.retro_run,C.c_void_p).value-sy['retro_run']
        s.l.retro_init()
    def env(s,cmd,d):
        cmd&=0xffff
        if cmd==10: s.fmt=C.cast(d,C.POINTER(C.c_int))[0];return True
        if cmd in(9,31,30): C.cast(d,C.POINTER(C.c_char_p))[0]=s.sys;return True
        if cmd==27: C.cast(d,C.POINTER(C.c_void_p))[0]=C.cast(s.lf,C.c_void_p).value;return True
        if cmd==15:
            v=C.cast(d,C.POINTER(VAR))[0];k=v.key.decode()
            s.asked[k]=1
            if k in s.opts: C.cast(d,C.POINTER(VAR))[0].value=s.opts[k];return True
            return False
        if cmd==3: C.cast(d,C.POINTER(C.c_bool))[0]=True;return True
        return False
    def vid(s,d,w,h,p):
        if not d or not s.want:return
        b=C.string_at(d,p*h)
        if s.fmt==1:a=np.frombuffer(b,np.uint8).reshape(h,p)[:,:w*4].reshape(h,w,4)[:,:,[2,1,0]]
        else:
            q=np.frombuffer(b,np.uint16).reshape(h,p//2)[:,:w].astype(int);a=np.stack([(q>>11)*255//31,(q>>5&63)*255//63,(q&31)*255//31],2).astype(np.uint8)
        s.frame=a
    def aub(s,d,n):
        if s.keep:s.audio.append(C.string_at(d,n*4))
        return n
    def inp(s,port,dev,idx,i):
        if port:return 0
        if dev==1:
            if i==256:return sum(1<<k for k in s.keys)
            return int(i in s.keys)
        if dev==3:return int(i in s.kb)
        return 0
    def load(s,path):
        s.buf=open(path,'rb').read();s.cbuf=C.create_string_buffer(s.buf,len(s.buf));g=GI(path.encode(),C.cast(s.cbuf,C.c_void_p),len(s.buf),None)
        return s.l.retro_load_game(C.byref(g))
    def run(s):s.l.retro_run()
    def mem(s,n,sz,off=0):return C.string_at(s.base+s.sy[n]+off,sz)
    def poke(s,n,data,off=0):C.memmove(s.base+s.sy[n]+off,data,len(data))
    def shot(s,f,k=2):
        from PIL import Image
        im=Image.fromarray(s.frame);im.resize((im.width*k,im.height*k),0).save(f)
B,Y,SEL,START,UP,DOWN,LEFT,RIGHT,A,X,L,R=range(12)
