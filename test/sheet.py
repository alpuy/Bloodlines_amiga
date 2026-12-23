# junta capturas cNN.png: sheet.py salida ncol zona...
import sys,os;from PIL import Image
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build','shots','')
I=[Image.open(D+'c%02d.png'%int(z)) for z in sys.argv[3:]];n=int(sys.argv[2]);w,h=I[0].size
S=Image.new('RGB',(w*n,h*((len(I)+n-1)//n)))
for i,m in enumerate(I):S.paste(m,(i%n*w,i//n*h))
S.save(D+sys.argv[1])
