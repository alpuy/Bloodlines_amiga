# arnes de la A1200 (PUAE): arranca, inyecta el programa en RAM, lee memoria, perfila
import sys,struct,os,subprocess;from lr import *
import lr
HZ=int(os.environ.get('HZ','50'))       # refresco del port: 50 o 60
T=os.path.dirname(os.path.abspath(__file__));H=os.path.join(T,'..');B=os.environ.get('BUILD') or H+'/build'
UAE=H+'/emu/libretro-uae/puae_libretro.so';GX=H+'/emu/Genesis-Plus-GX/genesis_plus_gx_libretro.so';SH=B+'/shots';os.makedirs(SH,exist_ok=True)
OPT={'puae_model':b'A1200OG','puae_video_standard':b'NTSC','puae_cpu_compatibility':b'exact','puae_video_resolution':b'lores','puae_video_vresolution':b'single','puae_crop':b'disabled','puae_floppy_speed':b'0','puae_floppy_sound':b'100','puae_immediate_blits':b'false','puae_kickstart':b'auto','puae_sound_filter':b'off','puae_vkbd_transparency':b'0%','puae_statusbar':b'bottom','puae_use_whdload':b'disabled','puae_gfx_framerate':b'disabled'}
class Amiga(Core):
    def __init__(s,fast=False,adf=None,**o):
        s.fast=fast;s.gb=0;op=dict(OPT);op.update({k:v.encode() for k,v in (x.split('=') for x in os.environ.get('UAE','').split(',') if x)});op.update(o)   # UAE=opcion=valor,...
        if fast:op['puae_model']=b'A1200'
        super().__init__(UAE,B+'/sys',op)
        s.l.retro_get_memory_data.restype=C.c_void_p
        for f in('retro_set_controller_port_device',):pass
        assert s.load(adf or B+'/dev.adf')
        F=lambda n,r,*a:C.CFUNCTYPE(r,*a)(s.base+s.sy[n])
        u=C.c_uint32;s.rl=F('dbg_rl',u,u);s.wl_=F('dbg_wl',None,u,u);s.wb=F('dbg_wb',None,u,u);s.rb=F('dbg_rb',u,u);s.reg=F('dbg_reg',u,C.c_int)
        v=lambda n:u.from_address(s.base+s.sy[n]);s.prof_on=v('dbg_prof_on');s.histn=v('dbg_histn');s.brk=v('dbg_brk');s.brkhit=v('dbg_brkhit')
        s.prof=np.ctypeslib.as_array((u*(1<<23)).from_address(s.base+s.sy['dbg_prof']));s.hist=np.ctypeslib.as_array((u*65536).from_address(s.base+s.sy['dbg_hist']))
        s.syms={}
    def chip(s):return s.l.retro_get_memory_data(2)
    def rd(s,a,n):return C.string_at(s.chip()+a,n) if a+n<=0x200000 else bytes(s.rb(a+i) for i in range(n))
    def wr(s,a,b):
        if a+len(b)<=0x200000:C.memmove(s.chip()+a,bytes(b),len(b))
        else:
            for i,x in enumerate(b):s.wb(a+i,x)
    def A(s,a):return a if isinstance(a,int) else s.syms[a]
    def b(s,a):return s.rd(s.A(a),1)[0]
    def w(s,a):return struct.unpack('>H',s.rd(s.A(a),2))[0]
    def l_(s,a):return struct.unpack('>I',s.rd(s.A(a),4))[0]
    def ww(s,a,v):s.wr(s.A(a),struct.pack('>H',v&0xffff))
    def save(s):
        n=s.l.retro_serialize_size();b=C.create_string_buffer(n);assert s.l.retro_serialize(b,n);return b,n
    def restore(s,x):assert s.l.retro_unserialize(*x)
    def boot(s,imgs,entry):
        for f in range(4000):
            s.want=False;s.run()
            if s.l_(0x1ffff4)==0x52454459:break
        else:raise SystemExit('no arranca')
        for a,d in imgs:s.wr(a,d)
        s.wr(0x1ffffc,struct.pack('>I',entry));s.wr(0x1ffff8,struct.pack('>I',int(os.environ.get('CACR','0x2909'),16)));s.wr(0x1ffff0,b'GOGO');return f
