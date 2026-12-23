import os
B=os.environ.get('BUILD') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build');B=os.path.join(B,'')
# traduce la imagen A del driver Z80 a 68000.  A=d0 BC=d1 DE=d2 HL=d3 A'=d4 flags=d6 tmp=d7 IX=a5 RAM=a6 banco-0x8000=a4
import re,sys,math
import z80trace as za
s,tabs=za.s,za.tabs
SKIP=[(0,8),(8,0x1e3),(0x1f9,0x205),(0x528,0x55f),(0x1e40,0x1ef0)]
code=[a for a in sorted(s) if not any(l<=a<h for l,h in SKIP)]
R={'b':('d1',1),'c':('d1',0),'d':('d2',1),'e':('d2',0),'h':('d3',1),'l':('d3',0)};P={'bc':'d1','de':'d2','hl':'d3'}
out=[];nl=[0]
def E(x):out.append('\t'+x)
def lab():nl[0]+=1;return 'Z%d'%nl[0]
def N(x):return int(x,16) if x.startswith('0x') else int(x)
def mem(p,wr=None,rd='%d0'):     # (rr) <-> byte
    d=P[p];a=lab();b=lab()
    E('moveq #0,%d7');E('move.w %%%s,%%d7'%d);E('jbmi '+a)
    E('move.b (%%a6,%%d7.l),%s'%rd if wr is None else 'move.b %s,(%%a6,%%d7.l)'%wr)
    if wr is None:
        E('jbra '+b);out.append(a+':');E('move.b (%%a4,%%d7.l),%s'%rd);out.append(b+':')
    else:out.append(a+':')
def ea(o):
    m=re.match(r'\(ix(?:\+(0x[0-9a-f]+|\d+))?\)$',o)
    if m:return '%d(%%a5)'%N(m[1] or '0')
    m=re.match(r'\((0x[0-9a-f]+)\)$',o)
    if m:return '%d(%%a6)'%N(m[1])
def src(o):                       # operando legible de 8 bits
    if o=='a':return '%d0'
    if o in R:
        d,h=R[o]
        if not h:return '%'+d
        E('move.w %%%s,%%d7'%d);E('lsr.w #8,%d7');return '%d7'
    if o[1:-1] in P:mem(o[1:-1],rd='%d5');return '%d5'
    e=ea(o)
    if e:return e
    return '#%d'%N(o)
def setr(o,sr):
    if o=='a':E('move.b %s,%%d0'%sr);return
    if o in R:
        d,h=R[o]
        if h:
            if sr=='#0':E('andi.w #0xff,%%%s'%d);return
            E('ror.w #8,%%%s'%d);E('move.b %s,%%%s'%(sr,d));E('ror.w #8,%%%s'%d)
        else:E('move.b %s,%%%s'%(sr,d))
        return
    if o[1:-1] in P:mem(o[1:-1],wr=sr);return
    e=ea(o)
    if sr=='#0':E('clr.b '+e)
    else:E('move.b %s,%s'%(sr,e))
SF=lambda:E('move.w %sr,%d6')
LF=lambda:E('move.w %d6,%ccr')
def LX():LF();E('scs %d7');E('add.b %d7,%d7')
CC={'z':'eq','nz':'ne','c':'cs','nc':'cc','p':'pl','m':'mi'}
ex=False
for a in code:
    n,t=s[a];t=t.lower().strip();out.append('L_%x:'%a)
    m=re.match(r"(\S+)\s*(.*)$",t);op=m[1];ar=[x.strip() for x in m[2].split(',')] if m[2] else []
    if op=='exx':ex=not ex;continue
    if ex:continue                # solo selecciona el puerto del YM2612
    if op=='ld':
        d,q=ar
        if d in P:
            if q.startswith('('):
                k=N(q[1:-1]);E('move.b %d(%%a6),%%%s'%(k+1,P[d]));E('lsl.w #8,%%%s'%P[d]);E('move.b %d(%%a6),%%%s'%(k,P[d]))
            else:E('move.w #%d,%%%s'%(N(q),P[d]))
        elif q in P:
            k=N(d[1:-1]);E('move.b %%%s,%d(%%a6)'%(P[q],k));E('move.w %%%s,%%d7'%P[q]);E('lsr.w #8,%d7');E('move.b %%d7,%d(%%a6)'%(k+1))
        elif d=='ix':E('lea %d(%%a6),%%a5'%N(q))
        else:setr(d,src(q))
    elif op in('inc','dec'):
        k='addq' if op=='inc' else 'subq';o=ar[0]
        if o in P:E('%s.w #1,%%%s'%(k,P[o]))
        elif o in R and R[o][1]:E('%si.w #0x100,%%%s'%(k[:3],R[o][0]))
        elif o=='a' or o in R:E('%s.b #1,%s'%(k,'%d0' if o=='a' else '%'+R[o][0]));SF()
        elif o=='(hl)':
            E('moveq #0,%d7');E('move.w %d3,%d7');E('%s.b #1,(%%a6,%%d7.l)'%k);SF()
        else:E('%s.b #1,%s'%(k,ea(o)));SF()
    elif op=='add' and ar[0] in('hl','ix'):
        if ar[0]=='ix':E('adda.w %%%s,%%a5'%P[ar[1]])
        else:E('add.w %%%s,%%d3'%(P[ar[1]]));SF()
    elif op=='sbc':assert ar==['hl','de'];LX();E('subx.w %d2,%d3');SF()
    elif op=='adc':q=src(ar[1]);E('move.b %s,%%d5'%q);LX();E('addx.b %d5,%d0');SF()
    elif op in('add','sub','cp','and','or','xor'):
        o=ar[-1];k={'add':'add','sub':'sub','cp':'cmp','and':'and','or':'or','xor':'eor'}[op]
        if op=='xor' and o=='a':E('moveq #0,%d0')
        elif op in('or','and') and o=='a':E('tst.b %d0')
        elif op=='xor':q=src(o);E('eori.b %s,%%d0'%q)
        else:q=src(o);E('%s.b %s,%%d0'%(k,q))
        SF()
    elif op in('sla','srl','sra','rl','rr'):
        k={'sla':'lsl','srl':'lsr','sra':'asr','rl':'roxl','rr':'roxr'}[op];o=ar[0]
        if op[0]=='r':LX()
        if o=='a' or not R[o][1]:E('%s.b #1,%s'%(k,'%d0' if o=='a' else '%'+R[o][0]));SF()
        else:
            # rotaciones que conserven X: usar move/swap por byte
            d=R[o][0];E('ror.w #8,%%%s'%d);E('%s.b #1,%%%s'%(k,d));SF();E('ror.w #8,%%%s'%d)
    elif op in('bit','set','res'):
        o=ar[1];b=ar[0];k={'bit':'btst','set':'bset','res':'bclr'}[op]
        if o in R:E('%s #%d,%%%s'%(k,N(b)+8*R[o][1],R[o][0]))
        else:E('%s #%s,%s'%(k,b,ea(o)))
        if op=='bit':SF()
    elif op in('jp','jr'):
        if len(ar)==2:LF();E('jb%s L_%x'%(CC[ar[0]],N(ar[1])))
        else:E('jbra L_%x'%N(ar[0]))
    elif op=='call':
        k=N(ar[0])
        if a in tabs:
            E('move.w #0x00ff,%d7');E('and.w %d0,%d7');E('cmpi.w #%d,%%d7'%len(tabs[a]));q=lab();E('jbcc '+q)
            E('add.w %d7,%d7');E('add.w %d7,%d7');E('jmp %s_t(%%pc,%%d7.w)'%q);out.append(q+'_t:')
            for x in tabs[a]:E('bra.w L_%x'%x)
            out.append(q+':');E('rts')
        else:E('jbsr L_%x'%k)
    elif op=='ret':
        if ar:
            q=lab();LF();E('jb%s %s'%(CC[{'z':'nz','nz':'z','c':'nc','nc':'c','p':'m','m':'p'}[ar[0]]],q));E('rts');out.append(q+':')
        else:E('rts')
    elif op=='push':
        if ar[0]=='af':E('move.w %d0,-(%sp)')
        else:E('move.w %%%s,-(%%sp)'%P[ar[0]])
    elif op=='pop':
        if ar[0]=='af':E('move.w (%sp)+,%d0')
        else:E('move.w (%%sp)+,%%%s'%P[ar[0]])
    elif op=='ex':
        if ar[0]=='af':E('exg %d0,%d4')
        else:assert ar==['de','hl'],(hex(a),t);E('exg %d2,%d3')
    elif op=='rst':E('jbsr L_%x'%N(ar[0]))
    elif op=='ccf':E('eori.w #1,%d6')
    elif op=='nop':pass
    elif op=='djnz':raise SystemExit('djnz')
    else:raise SystemExit((hex(a),t))
# caidas fuera de bloque
nxt={a+s[a][0] for a in code}-set(code)
fall=[hex(a) for a in code if a+s[a][0] not in s and not re.match(r'(jp|jr) 0x|ret$|jp 0x',s[a][1].lower())and a not in tabs]
print('caidas',fall,file=sys.stderr)
# ---- elimina guardados de flags que nadie usa
def peep(L):
    SFi,LFi='\tmove.w %sr,%d6','\tmove.w %d6,%ccr'
    lab={l[:-1]:i for i,l in enumerate(L) if l.endswith(':')}
    BR=re.compile(r'\tj?b(ra|sr|eq|ne|cs|cc|pl|mi)\S*\s+(\S+)$')
    def ins(l):return l.startswith('\t')
    # vida de d6 (hacia atras, por punto fijo)
    n=len(L);live=[False]*(n+1);ch=True
    rts_live=False
    while ch:
        ch=False
        for i in range(n-1,-1,-1):
            l=L[i];nx=live[i+1]
            if l==SFi:v=False
            elif l==LFi or '%d6' in l:v=True
            elif not ins(l):v=nx
            else:
                o=l.strip().split()[0]
                if o=='rts':v=RET
                elif o=='jmp':v=True
                elif o in('jbra','bra.w'):v=live[lab[l.split()[-1]]] if l.split()[-1] in lab else True
                elif o=='jbsr':
                    t=l.split()[-1];v=live[lab[t]] if t in lab else True
                    if t not in lab or True:v=v or nx
                elif BR.match(l) and l.split()[-1] in lab:v=nx or live[lab[l.split()[-1]]]
                else:v=nx
            if v!=live[i]:live[i]=v;ch=True
    out=[];kill=0
    for i,l in enumerate(L):
        if l==SFi and not live[i+1]:kill+=1;continue
        out.append(l)
    # SF seguido de LF y salto: los flags siguen intactos en CCR
    res=[];k2=0
    for l in out:
        if l==LFi:
            j=len(res)-1
            while j>=0 and res[j].endswith(':') and res[j][:-1] not in used:j-=1
            if j>=0 and res[j]==SFi:k2+=1;continue
        res.append(l)
    print('flags eliminados',kill,'cargas',k2,'de',L.count(SFi),L.count(LFi),file=sys.stderr)
    return res
RET=True
used={w for l in out if l.startswith('\t') for w in re.findall(r'[LZ]_?[0-9a-f]+(?:_t)?',l)}
out=peep(out);out=peep(out)
open(B+'zdrv.s','w').write('| generado por z80to68k.py\n'+'\n'.join(out)+'\n')
print(len(out),'lineas',file=sys.stderr)
