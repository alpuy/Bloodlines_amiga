# video.py zona|intro segundos salida "rotulo": graba el port en marcha (imagen y sonido) en un clip sin perdida (UAE=opcion=valor,...)
import sys;Z_=sys.argv[1];SEC=float(sys.argv[2]);OUT=sys.argv[3];TXT=sys.argv[4];sys.argv=['x','L','1','0','100']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
import wave,subprocess
a=Amiga(fast=True,**{k:v.encode() for k,v in (x.split('=') for x in __import__('os').environ.get('UAE','').split(',') if x)});N=round(SEC*60);SR=44100
if Z_=='intro':
    load(a)
    while a.w(a.gb+0x109000)<1165:a.want=False;a.run()
else:
    z=int(Z_);snap=am_menu(a);a.restore(snap)
    for f in range(4000):
        if a.w(a.gb+0x109002)!=9:a.ww(a.gb+0x10fb2a,z)
        elif a.w(a.gb+0x1090d0)>=4:break
        key(a,0x44,f%60<6);a.want=False;a.run()
    key(a,0x44,0)
    for f in range(60):a.want=False;a.run()
ff=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','320x224','-r','60','-i','-','-c:v','ffv1',OUT+'.mkv'],stdin=subprocess.PIPE)
a.keep=True;a.audio=[];s0=a.w('shown');p0=a.w('steps')
for f in range(N):
    if Z_!='intro':
        t=f%150;key(a,0x4e,not 62<=t<88);key(a,0x31,20<=t<26 or 64<=t<70);key(a,0x32,100<=t<118);key(a,0x31,20<=t<26 or 64<=t<70 or 108<=t<114)
    a.want=True;a.run();ff.stdin.write(np.ascontiguousarray(np.asarray(a.frame)[9:233,20:340]).tobytes())
ff.stdin.close();ff.wait()
x=np.frombuffer(b''.join(a.audio),'<i2').reshape(-1,2).astype(float);n=int(SEC*SR);y=np.zeros((n,2))
src=np.arange(n)*len(x)/n                            # el emulador va a 59,8 Hz: se ajusta a 60 exactos
for c in(0,1):y[:,c]=np.interp(src,np.arange(len(x)),x[:,c])
k=int(.12*SR);r=np.linspace(0,1,k)[:,None];y[:k]*=r;y[-k:]*=r[::-1]
w=wave.open(OUT+'.wav','wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes(np.clip(y,-32768,32767).astype('<i2').tobytes());w.close();open(OUT+'.txt','w').write(TXT)
print(Z_,'img/s %.0f'%(((a.w('shown')-s0)&0xffff)/SEC),'pasos/s %.0f'%(((a.w('steps')-p0)&0xffff)/SEC),'rms %.0f'%y.std(),'muestras',len(x),'crash',a.w('crashvec'))
