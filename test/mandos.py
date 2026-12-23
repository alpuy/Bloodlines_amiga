# mandos.py: prueba joystick y mando de CD32 (que accion provoca cada boton) -> build/shots/mandos.png
import sys;sys.argv=['x','L','1','0','100']
exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/compare.py').read().split("if __name")[0])
import lr
W=Image.new('RGB',(320*7,448))
for j,dev in enumerate((0x105,0x205)):
    a=Amiga(fast=True);snap=am_menu(a);am_run(a,snap,1);a.l.retro_set_controller_port_device(0,dev)
    for i,k in enumerate((None,lr.B,lr.A,lr.RIGHT,lr.Y,lr.X,lr.START)):
        a.keys=set();a.want=False
        for f in range(70):a.run()
        for f in range(16):a.keys={k} if k is not None else set();a.want=f==15;a.run()
        W.paste(Image.fromarray(a.frame).crop((20,9,340,233)),(i*320,j*224))
        if k==lr.START:break
W.save(SH+'/mandos.png')
