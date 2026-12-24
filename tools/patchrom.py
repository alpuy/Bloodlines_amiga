# genera el programa parcheado (Amiga) a partir de la ROM + analisis: python3 patchrom.py [base sufijo]
import struct,pickle,re,subprocess,sys,os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build');B=os.path.join(B,'')
rom=open(B+'game.bin','rb').read();r=bytearray(rom)
seen,_=pickle.load(open(B+'tr.pkl','rb'));cand,left=pickle.load(open(B+'cls.pkl','rb'))
L=lambda a:struct.unpack_from('>I',rom,a)[0];W=lambda a:struct.unpack_from('>H',rom,a)[0]
BASE=int(sys.argv[1],16) if len(sys.argv)>1 else 0;SUF=sys.argv[2] if len(sys.argv)>2 else '';H_=BASE>>16;assert not BASE&0xffff
sym={}
for l in subprocess.run(['m68k-linux-gnu-nm',B+'port'+SUF+'.elf'],capture_output=True,text=True).stdout.splitlines():
    p=l.split()
    if len(p)==3:sym[p[2]]=int(p[0],16)
def ww(a,*v):
    for x in v: struct.pack_into('>H',r,a,x&0xffff);a+=2
def wl(a,v): struct.pack_into('>I',r,a,v)
def expect(a,h):
    h=h.replace(' ','');assert rom[a:a+len(h)//2].hex()==h,(hex(a),rom[a:a+len(h)//2].hex(),h)
# ---- 1. reubicacion de RAM
rel=set();skipped=[]
own={}
for a,(s,m,o) in seen.items():
    for k in range(a,a+s): own[k]=a
for a in range(0x200,len(rom)-3,2):
    v=L(a);h=v>>16
    if h not in(0xff,0xffff):continue
    if h==0xffff:
        if 0xeb8c0<=a<0xebd70 and 0x4000<=(v&0xffff)<0x4200: rel.add(a)
        continue
    if v in(0xff00ff,0xffffff):continue
    if a in own:
        o_=own[a];sz_,mn_,op_=seen[o_]
        if o_!=a and a+4<=o_+sz_ and re.search(r'\$(ff)?ff%04x\b'%(v&0xffff),op_): rel.add(a)
        elif o_!=a: skipped.append((hex(o_),mn_,op_))
    elif a in cand:
        if 0xEF00<=a<0x10500 or 0x51000<=a<0xEB000: continue
        rel.add(a)
    elif 0xB0F0<=a<0xB800 or 0x27300<=a<0x27b80 or 0x2aa00<=a<0x2aa3e or 0x2aaa0<=a<0x2aae0 or 0x3132c<=a<0x31358 or 0x31898<=a<0x318a8: rel.add(a)
for a in rel: ww(a,0x10+H_)
# ---- 2. accesos al VDP
sites=0
areas=[(0x302,0x9000),(0xa000,0xe700),(0x15000,0x51200)]
JS=lambda n:(0x4eb9,sym[n]>>16,sym[n]&0xffff)
reg_ctl={0x33c0:'x_ctrl_d0',0x33c1:'x_ctrl_d1',0x33d8:'x_ctrl_a0p',0x23c5:'x_ctrll_d5',0x23c6:'x_ctrll_d6'}
reg_dat={0x33c0:'x_data_d0',0x33c1:'x_data_d1',0x33c2:'x_data_d2',0x33c3:'x_data_d3',0x33c6:'x_data_d6'}
handled=set()
for lo,hi in areas:
    for a in range(lo,hi,2):
        op=W(a)
        if op==0x33fc and L(a+4) in(0xc00000,0xc00004): ww(a,0x4e41);handled.add(a+4)
        elif op==0x23fc and L(a+6) in(0xc00000,0xc00004): ww(a,0x4e42);handled.add(a+6)
        elif op==0x33f9 and L(a+6) in(0xc00000,0xc00004): ww(a,0x4e43);handled.add(a+6)
        elif op==0x33f9 and L(a+2)==0xc00008: ww(a,0x4e43);handled.add(a+2)
        elif op==0x0c39 and L(a+4)==0xc00008: ww(a,0x4e44);handled.add(a+4)
        elif op==0x4a39 and L(a+2)==0xc00008: ww(a,0x4e71,0x4e71,0x4e71);handled.add(a+2)
        elif L(a+2)==0xc00004 and op in reg_ctl: ww(a,*JS(reg_ctl[op]));handled.add(a+2)
        elif L(a+2)==0xc00000 and op in reg_dat: ww(a,*JS(reg_dat[op]));handled.add(a+2)
        else: continue
        sites+=1
def jmp(a,n): ww(a,0x4ef9,sym[n]>>16,sym[n]&0xffff)
def jsr(a,n): ww(a,*JS(n))
# ---- 2b. punteros de 16 bits (movea.w extiende el signo: FFFFxxxx -> 0010xxxx)
stubs={};sp_=0x242c
for a,(sz,m,o) in sorted(seen.items()):
    if m!='movea.w' or '#' in o or a in(0x3bb4a,0x3016a): continue
    op=W(a)
    if sz==4:
        k=rom[a:a+4]
        if k not in stubs:
            an=op>>9&7;stubs[k]=sp_
            ww(sp_,op,W(a+2),0xd1fc|an<<9,0x0011+H_,0,0x4e75);sp_+=12
        if sp_>=0x24b8 and sp_<0x2500: sp_=0x2500
        assert sp_<=0x2540
        ww(a,0x4eb8,stubs[k])
    elif op in(0x3849,0x3a49,0x3c49): ww(a,op&~0x1000)       # movea.w a1,aN -> .l
    elif op in(0x3a5f,0x325f): ww(a,op&~0x1000)              # (a7)+ -> .l (ver 1bbe8)
    elif op==0x3858: ww(a,0xa005)
    elif op==0x3a58: ww(a,0xa006)
    else: raise SystemExit(('movea.w',hex(a),o))
for a in(0x1bbe8,0x1bc14):
    expect(a,'3f093f0d');ww(a,0x2f09,0x2f0d)
print('stubs movea.w',len(stubs))
# ---- 3. rutinas completas reemplazadas
for a,h,n in((0xbee,'7c00','x_fill'),(0xc44,'49f9','x_cramclr'),(0x11de,'49f9','x_paldma'),(0x139e,'7a00','x_vword'),
           (0x2422,'4bf9','x_dma'),(0x24f8,'0241','x_dma2'),(0x32618,'49f9','x_satdma'),(0x3269e,'49f9','x_sat2dma'),
           (0xa75c,'4bf9','x_tilemap'),(0x858,'33fc','x_pads')):
    expect(a,h);jmp(a,n)
expect(0x215a,'20bc4000');jsr(0x215a,'x_vs20');ww(0x2160,0x4e75)       # 20 escrituras de VSRAM
# 2016..2272: accesos por (a0)
for a in range(0x2020,0x215a,2):
    op=W(a)
    if a in seen:
        if op==0x30bc: ww(a,0x4e45)
        elif op==0x20bc: ww(a,0x4e46)
        elif op==0x2179: assert W(a+6)==0xfffc;ww(a,0x4e47)
        elif op==0x3080: ww(a,0x4e48)
        elif seen[a][2].endswith('(a0)'): print('ojo',hex(a),seen[a])
# e054, e60c: por (a5)
for lo,hi in((0xe054,0xe076),(0xe60c,0xe65e)):
    a=lo
    while a<hi:
        op=W(a)
        if op==0x2b45: expect(a+2,'0004');ww(a,0xa001)
        elif op==0x3a84: ww(a,0xa002)
        elif op==0x2b7c: expect(a+6,'0004');ww(a,0xa003)
        elif op==0x3abc: ww(a,0xa004)
        a+=seen[a][0]
# bloques de HBlank con punteros
for a,n,end in((0x3384,'x_cram3384',0x33aa),(0x28610,'x_cram64',0x28658),(0x2b6d4,'x_vsall',0x2b70e),(0x2b72a,'x_vscopy',0x2b75a)):
    assert W(a) in(0x237c,0x217c);jsr(a,n);ww(a+6,0x6000|(end-(a+8)))
# ---- 4. arranque, vectores y VBlank
wl(0x4,sym['_start']);
for v in range(2,64): 
    wl(v*4,sym['x_crash'] if v<24 or v>=48 else sym['x_spur'])
for n,s in((1,'x_trap1'),(2,'x_trap2'),(3,'x_trap3'),(4,'x_trap4'),(5,'x_trap5'),(6,'x_trap6'),(7,'x_trap7'),(8,'x_trap8')): wl(0x80+n*4,sym[s])
wl(10*4,sym['x_linea'])
wl(26*4,sym['x_level2']);wl(27*4,sym['x_level3']);wl(30*4,sym['x_level6'])
expect(0x3fc,'027cf8ff6102');ww(0x3fc,0x4ef9);wl(0x3fe,sym['x_idle'])
expect(0x4ca,'4eb90000afa6');jsr(0x4ca,'x_commit_hook')
expect(0x54e,'143900a10001');ww(0x54e,0x7400,0x4e71,0x4e71)        # region/consola
ww(0x52c,0x4279,0x10+H_,0xfb28,0x4e75)                                    # sin bloqueo regional
expect(0x11f68,'323900ff9c10');jsr(0x11f68,'x_vida')                    # truco de no perder vida
# ---- 5. sonido: bus Z80 siempre concedido, RAM Z80 virtual
for a in range(0xeb8c0,0xebd64,2):
    if W(a)==0x33fc and L(a+4) in(0xa11100,0xa11200): ww(a,*[0x4e71]*4)
    elif W(a)==0x0839 and L(a+4)==0xa11100: ww(a,0xb040,0x4e71,0x4e71,0x4e71)
    elif L(a)>>16==0xa0 and L(a)&0xffff<0x2000: ww(a,0x12+H_)
expect(0xebd22,'08140000');ww(0xebd22,0xb040,0x4e71)
expect(0xebd0e,'287c00a11100');wl(0xebd10,sym['sndbus'])
expect(0x856,'4e75');ww(0x842,0x4e75)
# ---- 6. codigo y tablas en memoria fast: jsr/jmp/lea absolutos y saltos indirectos
for a,(sz,m,o) in seen.items():
    if m in('jsr','jmp','lea.l') and sz==6 and W(a)&0x3f==0x39:
        v=struct.unpack_from('>I',r,a+2)[0]
        if 0x200<=v<0x100000: wl(a+2,v+BASE)
for a,op,x in((0x1099a,0x4ed0,7),(0x119dc,0x4ed0,7),(0x13700,0x4ed0,7),(0x13a40,0x4ed0,7),(0x143b8,0x4ed0,7),(0x1443c,0x4ed0,7),(0x25eac,0x4ed0,7),(0x31482,0x4ed0,7),
              (0x2e494,0x4ed1,8),(0x2e50a,0x4ed1,8)):
    assert W(a)==op,hex(a);ww(a,0xa000|x)
# comprobacion: refs hardware sin tratar en codigo
for a in range(0x302,0x51200,2):
    v=L(a)
    if v in(0xc00000,0xc00004,0xc00008,0xa11100,0xa10003) and a not in handled and (a in own): print('sin tratar',hex(a),seen.get(own[a]))
print('descartadas',len(skipped),skipped[:40]);print('reubicadas',len(rel),'vdp',sites)
open(B+'prog'+SUF+'.bin','wb').write(r)
diff=[i for i in range(len(rom)) if rom[i]!=r[i]];print('bytes cambiados',len(diff))
