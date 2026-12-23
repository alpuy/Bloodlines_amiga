# sonido.py zona segundos: graba la misma escena en Mega Drive y A1200 y compara el croma (que notas suenan) y el nivel
import sys;ZZ=int(sys.argv[1]);SEC=int(sys.argv[2]);sys.argv=['x','L','1','0','100']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name__")[0])
import wave
from scipy.signal import resample_poly,stft
def save(f,x,sr):
    w=wave.open(f,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr);w.writeframes(x.astype('<i2').tobytes());w.close()
def rate(so):
    class T(C.Structure):_fields_=[('fps',C.c_double),('sr',C.c_double)]
    class G(C.Structure):_fields_=[('w',C.c_uint*4),('ar',C.c_float)]
    class AV(C.Structure):_fields_=[('g',G),('t',T)]
    v=AV();so.l.retro_get_system_av_info(C.byref(v));return v.t.sr
c,buf,n=md_state();a=Amiga(fast=FAST);snap=am_menu(a)
rw=lambda q:struct.unpack('<H',c.mem('work_ram',2,q))[0]
c.l.retro_unserialize(buf,n)
for f in range(2000):
    if rw(0x9002)!=9:c.poke('work_ram',struct.pack('<H',ZZ),0xfb2a)
    if rw(0x9002)==9 and rw(0x90d0)>=4:break
    c.keys={START} if f%60<4 else set();c.want=False;c.run()
c.keys=set();c.keep=True;c.audio=[]
for f in range(60*SEC):c.run()
a.restore(snap);st0=None
for f in range(4000):
    if a.w(a.gb+0x109002)!=9:a.ww(a.gb+0x10fb2a,ZZ)
    if a.w(a.gb+0x109002)==9 and a.w(a.gb+0x1090d0)>=4:break
    key(a,0x44,f%60<6);a.want=False;a.run()
key(a,0x44,0);a.keep=True;a.audio=[];p0=a.w('sndt')
for f in range(60*SEC):a.run()
X=[]
for o,nm in((c,'md'),(a,'am')):
    x=np.frombuffer(b''.join(o.audio),'<i2').reshape(-1,2);sr=int(round(rate(o)));save(SH+'/%s%02d.wav'%(nm,ZZ),x,sr)
    m=x.astype(float).mean(1);print(nm,sr,len(m)/sr,'rms %.0f pico %d L/R %.0f/%.0f'%(m.std(),abs(x.astype(int)).max(),x[:,0].std(),x[:,1].std()));m=resample_poly(m,22050,sr);X.append(m)
print('pasos de sonido por s',((a.w('sndt')-p0)&0xffff)/SEC)
def chroma(m):
    f,t,Z=stft(m,22050,nperseg=4096,noverlap=4096-1024);P=abs(Z);k=(f>60)&(f<2000);b=np.round(12*np.log2(f[k]/440)).astype(int);bs=sorted(set(b));Q=np.array([P[k][b==q].max(0) for q in bs]);return np.log1p(Q/(Q.max()*.01))
A,Bc=map(chroma,X);n=min(A.shape[1],Bc.shape[1]);best=(-1,0)
for l in range(-40,41):
    u=A[:,max(0,l):n+min(0,l)];v=Bc[:,max(0,-l):n-max(0,l)];q=min(u.shape[1],v.shape[1]);r=np.corrcoef(u[:,:q].ravel(),v[:,:q].ravel())[0,1]
    if r>best[0]:best=(r,l)
print('correlacion de notas %.3f (desfase %d ms)'%(best[0],best[1]*1024/22.05))
print('control (desfase 3 s) %.3f'%np.corrcoef(A[:,130:n].ravel(),Bc[:,:n-130].ravel())[0,1],'transposicion',{d:round(float(np.corrcoef(A[max(0,d):len(A)+min(0,d),2:n].ravel(),Bc[max(0,-d):len(Bc)-max(0,d),:n-2].ravel())[0,1]),2) for d in(-12,-1,0,1,12)})
def spec(m):
    f,t,Z=stft(m,22050,nperseg=1024,noverlap=1024-256);return 20*np.log10(abs(Z)[::-1]+1)
from PIL import Image as I_
Q=[np.clip((spec(m)[:, :1000]-5)*5,0,255).astype(np.uint8) for m in X];I_.fromarray(np.vstack([Q[0][:, :min(q.shape[1] for q in Q)],np.full((4,min(q.shape[1] for q in Q)),255,np.uint8),Q[1][:, :min(q.shape[1] for q in Q)]])).save(SH+'/son%02d.png'%ZZ)
