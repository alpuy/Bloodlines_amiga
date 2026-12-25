/* Motor de video AGA: 8 planos = 4 del plano A (impares) + 4 del plano B (pares).
 * Indice de color = mezcla de los dos codigos de 4 bits (a,b):
 *   a=0        se ve B (b=0: fondo)          a=1..13  color del plano A
 *   a=15 / 14  sprite de paleta 0 / 1, b = color    b=15 (con a<14): marcador */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef signed char s8; typedef short s16; typedef int s32;
#define REG(o) (*(volatile u16*)(0xdff000+(o)))
#define REGL(o) (*(volatile u32*)(0xdff000+(o)))
extern u8 bigmem; extern u8 rom0[],gram[],vram[],zram[];
extern u16 regs[32],cram[64],vsram[64],curline;
extern u16 *evp; extern u8 *chiplo,*chiphi,*bq_rd,*bq_wr,*fcop[4],*fmark[4];
extern volatile u16 vblcnt; extern volatile u8 blt_run,nflip,fdone[3]; extern u8 paldirty,keymap[128];
extern void run_hint(void),flush_code(void);

#define NI __attribute__((noinline))
#define BPR 112
#define ROWB (BPR*4)
extern u8 pal50,medop,medio; extern volatile u8 gracia; extern volatile u16 reten,ultimo; static u16 vtop;    /* primera linea de barrido: 30 en NTSC, 60 en PAL */
#define NOTAG 0x07ff
#define MARK0 15
#define MARK1 14
static u16 h32,wt,wy=224;             /* modo de 256 puntos: imagen centrada; wy: linea donde empieza la ventana inferior */
static u16 Hc=26,HL=208,ytop;       /* filas del anillo, lineas, inicio del area de juego */
#define NC 4                    /* imagenes en marcha a la vez, contando la que se ve: listas de copper y de dibujos */
#define NB 3                    /* con fast, triple bufer: la CPU prepara una imagen mientras el blitter acaba la anterior */
static u8 nb=2,nc=2,cb; static u8 *clean[2],*buf[2][NB],*ones,*hud;
static u8 back,blank=1;
u16 frame=1;

/* ---------------------------------------------------------------- VRAM */
static u32 tbase[2048]; static u16 tver[2048],tmsk[2048],gver=1,bver[129];
static u8 tchg[2048],anychg; static u16 tcl[2048],ntc;      /* tiles cambiados desde la ultima imagen */
static u32 trow[2][2048],drow[2];                              /* filas del anillo que usan cada tile (bit 31: marcador) */
#define COLD __attribute__((optimize("Os","no-tree-loop-distribute-patterns")))     /* se ejecuta pocas veces: menos tamano */
static u8 rmin[2][64] __attribute__((aligned(4))),rmax[2][64] __attribute__((aligned(4))),ntd[2]={1,1};   /* ntd: el mapa ha cambiado */
#define NT(P) ((u16*)(vram+((P)?0xe000:0xc000)))
#define TSRC(t) ((const u8*)(tbase[t]+((u32)(t)<<5)))
static u8 opok[2048];                        /* opacidad por fila ya calculada (opq) */
static void chg(u32 t){ tver[t]=gver; opok[t]=0; bver[t>>4]=gver; tmsk[t]=0; u32 a=trow[0][t],b=trow[1][t]; if(a|b){ if(!tchg[t]){tchg[t]=1;anychg=1;tcl[ntc++]=t;} drow[0]|=a;drow[1]|=b;} }
static int igual(u32 t,u32 b){ const u32*p=(const u32*)TSRC(t),*q=(const u32*)(b+(t<<5)); for(u32 i=8;i--;)if(*p++!=*q++)return 0; return 1; }     /* animaciones que repiten tile */
static void own(u32 t){                      /* el tile pasa a vivir en la copia de VRAM */
    if(tbase[t]!=(u32)vram){ const u32*s=(const u32*)TSRC(t);u32*d=(u32*)(vram+(t<<5));
        for(int i=0;i<8;i++)d[i]=s[i]; tbase[t]=(u32)vram; } }
static void ntw(u32 a,u32 v){                /* a en C000..FFFE */
    u16*p=(u16*)(vram+a); if(*p==(u16)v)return; *p=v;
    u32 P=(a>>13)&1,r=(a>>7)&63,c=(a>>1)&63; ntd[P]=1; if(c<rmin[P][r])rmin[P][r]=c; if(c>rmax[P][r])rmax[P][r]=c; }
void vram_word(u32 a,u32 v){
    a&=0xfffe;
    if(a>=0xc000)ntw(a,v);
    else { if(a<0xa800){ gver++; own(a>>5); chg(a>>5); } *(u16*)(vram+a)=v; } }
static int isrom(u32 s){ return s<0x100000||(s-(u32)rom0)<0x100000; }
void vram_dma(u32 src,u32 dst,u32 words,u32 inc){
    const u16*s=(const u16*)src; gver++;
    if(inc!=2){
        if(dst>=0xa800&&dst<0xb000){ while(words--){ *(u16*)(vram+(dst&0xffff))=*s++; dst+=inc; } return; }
        while(words--){ vram_word(dst&0xffff,*s++); dst+=inc; } return; }
    while(words){
        u32 n;
        if(dst>=0x10000)dst&=0xffff;
        if(dst<0xa800){
            n=(0xa800-dst)>>1; if(n>words)n=words;
            u32 t=dst>>5,e=(dst+n*2-1)>>5;
            if(isrom((u32)s)&&!(dst&31)&&n>=16){
                u32 b=(u32)s-dst,k=n>>4; n=k<<4;
                while(k--){ if(tbase[t]!=b){ if((trow[0][t]|trow[1][t])&&igual(t,b))tbase[t]=b; else { tbase[t]=b;chg(t); } } t++; }
            } else {
                if(isrom((u32)s)&&(dst&31)&&n>16-((dst&31)>>1))n=16-((dst&31)>>1),e=t;
                if((dst&31)||n<16)own(t);
                if(((dst+n*2)&31)&&e!=t)own(e);
                u32 m=n>>1; const u32*q=(const u32*)s; u32*d=(u32*)(vram+dst);
                while(m--)*d++=*q++;
                if(n&1)*(u16*)d=*(const u16*)q;
                for(;t<=e;t++){tbase[t]=(u32)vram;chg(t);}
            }
        } else if(dst<0xc000){
            n=(0xc000-dst)>>1; if(n>words)n=words;
            const u16*q=s;u16*d=(u16*)(vram+dst); for(u32 m=n>>1;m--;q+=2,d+=2)*(u32*)d=*(const u32*)q; if(n&1)*d=*q;
        } else {
            n=(0x10000-dst)>>1; if(n>words)n=words;
            const u16*q=s;u32 a=dst; for(u32 m=n;m--;a+=2)ntw(a,*q++);
        }
        words-=n; s+=n; dst+=n*2;
    }
}
void vram_zero(u32 dst,u32 bytes){
    gver++;
    while(bytes>=2){
        dst&=0xfffe;
        if(dst<0xa800&&!(dst&31)&&bytes>=32){ u32*d=(u32*)(vram+dst),t=dst>>5; for(int i=0;i<8;i++)d[i]=0; tbase[t]=(u32)vram; chg(t); dst+=32;bytes-=32; }
        else { vram_word(dst,0); dst+=2;bytes-=2; } } }
static u32 tmask(u32 t){                     /* colores presentes en un tile */
    u32 m=tmsk[t]; if(m)return m;
    const u8*s=TSRC(t); for(int i=0;i<32;i++){ u32 b=s[i]; m|=(1<<(b>>4))|(1<<(b&15)); }
    return tmsk[t]=m; }

/* ---------------------------------------------------------------- codigos de color
 * tres espacios: 0 plano A, 1 plano B, 2 marcador */
static u8 code[3][4][16],rep[3][16],ncode[3]; static u16 have[3][4];
static const u8 cap[3]={13,14,13};
static u8 luz;                               /* el plano B solo lleva haces de luz: su codigo 8 (un bitplano) ilumina el color de A */
#define CAP(P) (cap[P]-((P)==1&&luz))
#define LK(P,k) ((k)+((P)==1&&luz&&(k)>=8))    /* codigo del color k-esimo */
#define NCOL 96
static u32 tn[3][4][256],tf[3][4][256],tn3[256],tf3[256]; /* tn3,tf3: sprites sin traducir */
static u32 sp2[16]; static u8 spr4[16];
static u8 psrc[256]; static u32 pmask[NCOL][8]; static u8 psrcn; static u8 lack; static u16 hold[3]={30,30,30}; static u16 lastrec[3]; static u32 errbase[3];
static u16 lut12[0x800];
static u32 dist(u32 i,u32 j){
    const u16*T=(const u16*)(gram+0xea00); u32 d=0;
    for(int k=0;k<2;k++){ u32 a=k?cram[i]:T[i],b=k?cram[j]:T[j];
        s32 r=((a>>1)&7)-((b>>1)&7),g=((a>>5)&7)-((b>>5)&7),l=((a>>9)&7)-((b>>9)&7);
        u32 e=3*r*r+4*g*g+2*l*l; if(e>d)d=e; }
    return d; }
static void setcode(u32 P,u32 p,u32 c,u32 k){
    code[P][p][c]=k; have[P][p]|=1<<c;
    const u8*C=code[P][p]; u32*N=tn[P][p],*F=tf[P][p];
    for(u32 o=0;o<16;o++){
        u32 a=sp2[k],b=sp2[C[o]];
        N[c<<4|o]=a<<1|b; N[o<<4|c]=b<<1|a; F[o<<4|c]=a<<1|b; F[c<<4|o]=b<<1|a; } }
static void psrc_build(void){
    for(u32 a=0;a<16;a++)for(u32 b=0;b<16;b++){
        u32 v;
        if(b==15&&a<14)v=65+a;
        else if(luz&&b==8&&a<14)v=80+a;
        else if(a==MARK0)v=b; else if(a==MARK1)v=16+b;
        else if(a)v=rep[0][a]; else v=b?rep[1][b]:64;
        psrc[spr4[a]|spr4[b]<<1]=v; }
    for(u32 i=0;i<NCOL*8;i++)((u32*)pmask)[i]=0;
    for(u32 i=0;i<256;i++)pmask[psrc[i]][i>>5]|=1u<<(i&31);
    psrcn=15; paldirty=1; }
#define SUELTA (*(volatile u16*)(gram+0x9002)!=9)      /* menus, intro, mapa: no se esta jugando */
static NI void need(u32 P,u32 p,u32 m){         /* asigna los colores que falten */
    m&=~(u32)have[P][p]&0xfffe; if(!m)return;
    for(u32 c=1;c<16;c++)if(m>>c&1){
        u32 i=p<<4|c,best=~0u,k=0;
        for(u32 j=1;j<=ncode[P];j++){ u32 d=dist(i,rep[P][LK(P,j)]); if(d<best){best=d;k=LK(P,j);} }
        if(ncode[P]>=CAP(P)&&(!SUELTA?best>40&&(best>errbase[P]+24||best>70):best>errbase[P]+4))lack|=1<<P;
        if(ncode[P]<CAP(P)){ k=++ncode[P]; k=LK(P,k); rep[P][k]=i; psrc_build(); }
        setcode(P,p,c,k?k:1); } }
static NI void visibles(u32 P,u8*hc); static void sprite_weights(u32 P,u32*wt); static u8 sdst[4]={0,1,3,3};   /* plano que lleva los sprites de cada paleta (2: A, 3: B) */
static void recode_plane(u32 P,u8*tmp){            /* tmp: 16 KB de trabajo */
    u8*hc=tmp; u16(*dm)[64]=(u16(*)[64])(tmp+8192);
    static u32 cw[64]; u8 mg[64],l[64]; u32 n=0;
    for(u32 i=0;i<64;i++)cw[i]=0,mg[i]=i;
    for(u32 i=0;i<2048;i++)((u32*)hc)[i]=0;
    const u16*t=P==2?(const u16*)(vram+0xb000):NT(P); u32 cells=P==2?256:4096;
    if(P<2&&SUELTA)visibles(P,hc);                /* pantallas sueltas: solo cuenta lo que se ve */
    else for(u32 i=0;i<cells;i++){ u32 w=t[i],k=(w>>2&0x1800)|(w&0x7ff); if(hc[k]!=255)hc[k]++; }
    if(!P&&(wt||wy<224)){ u32 W=h32?32:64; t=(const u16*)(vram+((regs[3]&(h32?0x3e:0x3c))<<10)); for(u32 i=0;i<W*28;i++)if(i<W*(wt>>3)||i>=W*(wy>>3)){ u32 w=t[i],k=(w>>2&0x1800)|(w&0x7ff); hc[k]=hc[k]>191?255:hc[k]+64; } }
    for(u32 k=0;k<8192;k++)if(hc[k]){ const u8*s=TSRC(k&2047); u32*W=cw+(k>>11<<4),m=hc[k];
        for(int i=0;i<32;i++){ W[s[i]>>4]+=m; W[s[i]&15]+=m; } }
    if(P<2)sprite_weights(P,cw);
    for(u32 i=0;i<64;i++)if((i&15)&&cw[i])l[n++]=i;
    if(n>CAP(P))for(u32 i=0;i<n;i++)for(u32 j=i+1;j<n;j++)dm[l[i]][l[j]]=dm[l[j]][l[i]]=dist(l[i],l[j]);
    while(n>CAP(P)){
        u32 best=~0u,bi=0,bj=1;
        for(u32 i=0;i<n;i++){ u32 a=cw[l[i]]; const u16*D=dm[l[i]]; for(u32 j=i+1;j<n;j++){
            u32 b=cw[l[j]],d=D[l[j]],w=(a<b?a:b)>>4; if(w>65535)w=65535;
            d=d*(w+1); if(d<best){best=d;bi=i;bj=j;} } }
        if(cw[l[bi]]<cw[l[bj]]){u32 x=bi;bi=bj;bj=x;}
        for(u32 i=0;i<64;i++)if(mg[i]==l[bj])mg[i]=l[bi];
        cw[l[bi]]+=cw[l[bj]]; l[bj]=l[--n]; }
    for(u32 p=0;p<4;p++){ have[P][p]=1; for(u32 c=0;c<16;c++)code[P][p][c]=0; for(u32 b=0;b<256;b++)tn[P][p][b]=tf[P][p][b]=0; }
    ncode[P]=n; for(u32 k=0;k<16;k++)rep[P][k]=0;
    for(u32 k=0;k<n;k++){ rep[P][LK(P,k+1)]=l[k]; for(u32 i=0;i<64;i++)if((i&15)&&mg[i]==l[k]&&(i==l[k]||cw[i]))setcode(P,i>>4,i&15,LK(P,k+1)); } }

/* peor error de los colores fundidos, con la paleta actual y la de destino */
static u32 colerr(u32 P){
    u32 w=0; for(u32 p=0;p<4;p++){ u32 m=have[P][p]&0xfffe; for(u32 c=1;m>>c;c++)if(m>>c&1){ u32 r=rep[P][code[P][p][c]],i=p<<4|c; if(r!=i){u32 d=dist(i,r);if(d>w)w=d;} } }
    return w; }
/* ---------------------------------------------------------------- cola del blitter */
struct node { u32 con,wm,c,b,a,d; u16 mc,mb,ma,md,size,pad; };
struct node*bq; u8*bq_lim; struct node*dq,*dqw,*dqlim; static struct node*dqb[NC]; static u32 dqn;   /* dq: dibujos de la imagen en curso, antes de encolarlos */
u16 dropped;
struct rect { u32 off; u16 size; u8 P,x; };
static struct rect*sr[NB+1][2]; static u32 nrect; static u32 srn[NB][2]; static u32 crm[NB][2][30][2]; static u8 ncr[NB][2],cur,nfull;   /* por imagen, plano y fila: palabras cambiadas */
extern void nodeput(const struct node*); extern u16 fage[4],stepv; extern volatile u16 shown; extern u8 pacing;
static u32 pmad; static u8 prest;       /* tipo de nodo: solo se escriben los registros que cambian respecto al anterior */
static NI void restl(const struct rect*r,u32 k,u8**C,u8**D){     /* copia de limpio a dibujo */
    struct node n; n.con=0x09f00000;n.wm=~0u;
    for(;k--;r++){ u32 m=BPR-(r->size&63)*2,ad=m<<16|m; n.a=(u32)C[r->P]+r->off;n.d=(u32)D[r->P]+r->off; n.ma=n.md=m;n.size=r->size;
        n.pad=!prest?3:ad==pmad?5:4; prest=1;pmad=ad; nodeput(&n); } }
#define WIN 0x80000000u
struct seg { s16 y0,y1; u16 S,line; u32 u; };
static struct plane { const struct seg*s,*e; u8*buf; struct rect*r; u16 P,x; } pb[2];
extern struct { u32 d; u16 ww; s16 x,y,top,bot; } bd;
extern void bobp(struct plane*,u32 con,u32 img);

/* ---------------------------------------------------------------- planos */
static struct seg sg[2][232]; static u16 nsg[2]; static u8 sidx[2][32],slong[2];   /* primer tramo que llega a cada fila de 8; hay tramos de 4 lineas o mas? */ static u32 Up[2];
static u8 rowhi[2][30]; static u32 hib[2][30][4]; static u16 tag[2][30][BPR]; static u8 wl[2][30],wr[2][30],smap[2][30];
static u8 shon; static u16 ev[3*1400]; static u16 *evend;

extern void tilc(u32*d,const u8*s,const u32*T,s32 step,u32 hf),tilb(u8*d,const u32*s);
static struct tcent { u32 src; u16 at,ver; u32 d[8]; } *tcache; static u32 ntcm; static u16 tcep[3];   /* tiles ya convertidos */
extern void tilb4(u8*d,struct tcent**e); extern void tilb2(u8*d,const u32*a,const u32*b);
static struct tcent*tq[4]; static u8*tqd; static u32 tqm;             /* hasta cuatro tiles contiguos pendientes de escribir */
static NI void tflush(void){ u32 m=tqm; tqm=0; if(m==15){tilb4(tqd,tq);return;} for(u32 k=0;m;m>>=1,k++)if(m&1){ if(m&2){ tilb2(tqd+k,tq[k]->d,tq[k+1]->d); m>>=1;k++; } else tilb(tqd+k,tq[k]->d); } }
static void draw_cell(u8*d,u32 w,u32 P){
    u32 t=w&0x7ff,p=w>>13&3; const u8*s; const u32*T=(w&0x800?tf:tn)[P][p]; s32 st=0;
    {   u32 m=tmsk[t]; if(!m)m=tmask(t); if(m&~(u32)have[P][p]&0xfffe)need(P,p,m); }
    s=TSRC(t);
    if(P==2){ if(w&0x1000){s+=28;st=-8;} for(int y=0;y<8;y++,s+=st,d+=192){ u32 l;
            if(w&0x800)l=((T[s[3]]<<2|T[s[2]])<<2|T[s[1]])<<2|T[s[0]]; else l=((T[s[0]]<<2|T[s[1]])<<2|T[s[2]])<<2|T[s[3]];
            s+=4; d[144]=l;d[96]=l>>8;d[48]=l>>16;d[0]=l>>24; } return; }
    u32 src=(u32)s,at=(w>>11&15)|P<<4|tcep[P]<<5; struct tcent*e=&tcache[(src>>5^src>>13^at*37)&ntcm];
    if(e->src!=src||e->at!=at||(tbase[t]==(u32)vram&&e->ver!=tver[t])){ if(tqm&&(tq[0]==e||tq[1]==e||tq[2]==e||tq[3]==e))tflush(); e->src=src;e->at=at;e->ver=tver[t]; if(w&0x1000){s+=28;st=-8;} tilc(e->d,s,T,4+st,w&0x800); }
    u32 k=(u32)d&3; d-=k; if(d!=tqd||(tqm>>k&1)){ if(tqm)tflush(); tqd=d; } tq[k]=e; if((tqm|=1<<k)==15)tflush(); }
/* celda animada: el mismo tile se repite por todo el fondo, se busca su conversion una vez por imagen */
static struct wm_ { u16 w,ep; u32 src; struct tcent*e; } *wmap; static u16 wep=1;
static inline void put_cell(u8*d,u32 w,u32 P){
    if(!wmap){ draw_cell(d,w,P); return; }
    struct wm_*m=&wmap[(w^w>>8)&255]; struct tcent*e=m->e;
    if(m->w!=w||m->ep!=wep||e->src!=m->src||(e->at&15)!=(w>>11&15)){
        draw_cell(d,w,P); u32 src=(u32)TSRC(w&0x7ff),at=(w>>11&15)|P<<4|tcep[P]<<5; m->w=w;m->ep=wep;m->src=src;m->e=&tcache[(src>>5^src>>13^at*37)&ntcm]; return; }
    u32 k=(u32)d&3; d-=k; if(d!=tqd||(tqm>>k&1)){ if(tqm)tflush(); tqd=d; } tq[k]=e; if((tqm|=1<<k)==15)tflush(); }
static NI void segs(u32 P){
    const u16*hs=(const u16*)(vram+((regs[13]&63)<<10))+P; u32 mode=regs[11]&3,n=0;
    u32 v=vsram[P]&511; const u16*e=ev; struct seg*s=sg[P]; u32 ph=~0u,pv=~0u,u=0;
    {   u32 d=(v-Up[P])&511; if(d>256)d-=512; u=Up[P]+d; if(u<0x10000)u+=208*232*512/8; Up[P]=u; }
    u32 y=ytop,U=u,yl=P?224:wy; u32 lo=u,K=0,Kp=0,pU=u;          /* K: recoloca en el anillo los tramos demasiado separados */
    if(!P&&wt){ s[0].y0=0; s[0].y1=wt; s[0].S=(-h32)&511; s[0].u=(u&~7)|WIN; s[0].line=(u&~7)%HL; n=1; y=wt; }
    while(y<yl){
        while(e<evend&&e[0]<y){ if(e[1]==0x40+P){ u32 d=(e[2]-u)&511; if(d>256)d-=512; U=u+d; } e+=3; }
        u32 h=(mode==3?hs[y*2]:mode==2?hs[(y&~7)*2]:hs[0]);
        if(h!=ph||U!=pv){
            if(U!=pU){ s32 d=U-lo; K=0; if(d>8||d<-8)if(d+224>(s32)(HL+ytop)+8||d<-(s32)HL/2)K=((pU+Kp+y+7)&~7)-((U+y)&~7); Kp=K; pU=U; }
            if(n)s[n-1].y1=y;
            s[n].y0=y; s[n].S=(-h-h32)&511; s[n].u=U+y; s[n].line=(U+y+K+P*64)%HL; n++; ph=h;pv=U;    /* B desfasado: que los dos anillos no den la vuelta en la misma linea */ }
        /* salta lineas iguales */
        y++;
        if(mode==0||mode==2){ u32 nx=mode?(y+7)&~7:224; if(e<evend){u32 k=e[0]+1;if(k<nx)nx=k>y?k:y;} if(nx>yl)nx=yl; y=nx; }
        else if(e>=evend){ const u16*q=hs+y*2; while(y<yl&&*q==(u16)h){q+=2;y++;} }
    }
    if(n)s[n-1].y1=yl;
    if(yl<224){ u32 b=((U+yl+7)&~7)-yl; s[n].y0=yl; s[n].y1=224; s[n].S=(-h32)&511; s[n].u=(b+yl)|WIN; s[n].line=(b+yl)%HL; n++; }
    /* parte por la vuelta del anillo */
    for(u32 i=0;i<n;i++){ u32 len=s[i].y1-s[i].y0;
        if(s[i].line+len>HL&&n<230){ for(u32 j=n;j>i+1;j--)s[j]=s[j-1];
            u32 k=HL-s[i].line; s[i+1]=s[i]; s[i].y1=s[i].y0+k; s[i+1].y0=s[i].y1; s[i+1].u+=k; s[i+1].line=0; n++; } }
    nsg[P]=n; { u32 k=0,g=0; for(u32 i=0;i<n;i++){ u32 z=s[i].y1; for(;k<28&&k*8<z;k++)sidx[P][k]=i; if(z-s[i].y0>=4)g=1; } slong[P]=n<=40||g; } }

/* Haces de luz (5-2): con sombra activa, un plano B de tiles vacios cuyas columnas prioritarias iluminan, inclinado linea a linea por
 * el scroll. Se pinta ya inclinado en el bitplano 3 de la copia limpia y se desplaza entero: un tramo en vez de 190. */
static u32 lzp[8],lzr[NB]; static u8 lze[224]; static u16 lzt[2],lzv[2]; static s16 lzfila;      /* patron de 256 px; filas cambiadas por imagen; inclinacion pintada; tiles vistos */
#define LZB 128                                /* linea de referencia: la del medio, para que cambien pocas */
static NI int haces(void){                    /* se puede? deja el patron en lzp */
    if(!bigmem||!ytop||!(regs[12]&8)||(regs[11]&3)!=3||evend!=ev||SUELTA)return 0;
    u32 v=vsram[1]&511; if(luz&&!ntd[1]&&lzfila==(s32)(v>>3)&&lzv[0]==tver[lzt[0]]&&lzv[1]==tver[lzt[1]])return 1;
    const u16*nt=NT(1),*o=nt+(((v+ytop)>>3&63)<<6); u32 p=0; lzt[0]=lzt[1]=o[0]&0x7ff;
    for(u32 c=0;c<64;c++){ u32 w=o[c],t=w&0x7ff; if((w^o[c&31])&0x8000)return 0; if(t!=lzt[0]&&t!=lzt[1]){ if(lzt[0]!=lzt[1])return 0; lzt[1]=t; } if(c<32)p=p<<1|w>>15; }
    if(!p||!(p+1))return 0; for(u32 k=0;k<2;k++){ lzv[k]=tver[lzt[k]]; if(tmask(lzt[k])!=1)return 0; }
    for(u32 r=(v+ytop)>>3;r<=(v+223)>>3;r++){ const u16*q=nt+((r&63)<<6); for(u32 c=0;c<64;c++)if(((q[c]^o[c])&0x8000)||((q[c]&0x7ff)!=lzt[0]&&(q[c]&0x7ff)!=lzt[1]))return 0; }
    ntd[1]=0; lzfila=v>>3; u32 ch=0; for(u32 i=0;i<8;i++){ u32 b=0; for(u32 k=0;k<4;k++)b=b<<8|(p>>(31-i*4-k)&1?255:0); ch|=b^lzp[i]; lzp[i]=b; }
    if(ch)for(u32 r=0;r<16;r++)((u32*)rmin[1])[r]=~0u,((u32*)rmax[1])[r]=0;
    return ch?2:1; }
static NI void luzseg(int todo){
    const s16*hs=(const s16*)(vram+((regs[13]&63)<<10))+1; s32 h0=hs[LZB*2]; struct seg*g=sg[1]; u32 m=0;
    g->y0=ytop;g->y1=224;g->S=(-h0-h32)&255;g->u=ytop;g->line=0; nsg[1]=1; for(u32 k=0;k<28;k++)sidx[1][k]=0; slong[1]=1;
    if(todo){ u32*q=(u32*)clean[1]; for(u32 n=HL*ROWB/4;n--;)*q++=0; }
    u8*d=clean[1]+3*BPR+8; const s16*q=hs+ytop*2;
    for(u32 y=ytop;y<224;y++,q+=2,d+=ROWB){ u32 e=(h0-*q)&255; if(!todo&&lze[y]==e)continue; lze[y]=e; m|=1u<<((y-ytop)>>3);
        u32 k=e&31,i=e>>5,L[8]; for(u32 j=0;j<8;j++,i++)L[j]=k?lzp[i&7]<<k|lzp[(i+1)&7]>>(32-k):lzp[i&7];
        u32*w=(u32*)d; for(u32 j=0;j<20;j++)*w++=L[j&7]; }
    lzr[cur]=m; }
static NI void visibles(u32 P,u8*hc){
    segs(P); const u16*nt=NT(P);
    for(u32 i=0;i<nsg[P];i++){ const struct seg*g=&sg[P][i]; if(g->u&WIN)continue;
        for(u32 y=g->y0;y<g->y1;){ u32 u=g->u+y-g->y0; const u16*row=nt+((u>>3&63)<<6); for(u32 c=g->S>>3,e=c+40;c<e;c++){ u32 w=row[c&63],k=(w>>2&0x1800)|(w&0x7ff); if(hc[k]!=255)hc[k]++; } y+=8-(u&7); } } }
/* junta las restauraciones contiguas: cada copia cuesta una interrupcion */
static NI u32 fuse(struct rect*r,u32 n){
    if(n<2)return n; struct rect*o=r,*e=r+n;
    for(struct rect*q=r+1;q<e;q++){ u32 a=o->off,b=q->off,sa=o->size,sb=q->size; s32 d=b-a;
        if(!((sa^sb)&63)){ if(d>=0){ if(d==(s32)(sa>>6)*BPR){ o->size=sa+(sb&~63u); continue; } } else if(-d==(s32)(sb>>6)*BPR){ o->off=b; o->size=sa+(sb&~63u); continue; } }
        if(!((sa^sb)>>6)){ s32 wa=(sa&63)*2,wb=(sb&63)*2;
            if(d>=0&&d<=wa){ if(d+wb>wa)o->size=(sa&~63u)|(d+wb)>>1; continue; }
            if(d<0&&-d<=wb){ s32 w=wa-d; if(w<wb)w=wb; o->off=b; o->size=(sa&~63u)|w>>1; continue; } }
        *++o=*q; }
    return o+1-r; }
static u8 cvis[2][30],anyhi[2]; static u32 hirows[2];
/* restaura de una vez lo cambiado en las ultimas nb imagenes: tramos de palabras por grupos de filas iguales */
#define NCR (bigmem?640:200)          /* 640 = peor caso: 2 planos x 29 filas x 11 tramos */
static struct rect*cr;
static NI u32 changes(struct rect*r){
    struct rect*r0=r;
    for(u32 P=0;P<2;P++){ u32 l0=0,l1=0,q0=0,any=0; for(u32 k=0;k<nb;k++)any|=ncr[k][P]; if(!any)continue;
        for(u32 q=0;q<=Hc;q++){ u32 a=0,b=0;
            if(q<Hc)for(u32 k=0;k<nb;k++)if(ncr[k][P]){ a|=crm[k][P][q][0]; b|=crm[k][P][q][1]; }
            if(a==l0&&b==l1)continue;
            if(l0|l1){ u32 of=q0*8*ROWB+8,h=((q-q0)*32)<<6; s32 st=-1,en=0;
                for(u32 w=0;w<2;w++){ u32 m=w?l1:l0; for(u32 x=w*32;m;x++,m<<=1)if(m&0x80000000u){
                    if(st<0)st=x; else if((s32)x-en>3&&r-r0<(s32)NCR-60){ r->P=P;r->off=of+st*2;r->size=h|(en-st+1);r++; st=x; }
                    en=x; } }
                r->P=P;r->off=of+st*2;r->size=h|(en-st+1);r++; }
            l0=a;l1=b;q0=q; } }
    return r-r0; }
static u32 obm[3][30][4];                 /* celdas no vacias por fila: A sin prioridad, B con ella, A con ella */
static u32 (*lop)[BPR/4+1],lok,lnz,bok[8];         /* bok: bloques de 4x4 celdas al dia */  /* pixeles prioritarios opacos de cada linea del anillo B; lok: filas al dia */
static u32 (*NW)[256]; static struct blq { struct bob*b; u32 id; u8 y0; } (*bl)[BPR/4];      /* de trabajo; solo con fast */
#define CMK(c) (cmk[r][(c)>>6]|=0x80000000u>>((c)>>1&31))
#define OCU(c,w) do{ u32 z__=0x80000000u>>((c)&31),k__=(c)>>5,t__=(w)&0x7ff,l__=tmsk[t__]; if(!l__)l__=tmask(t__); l__=l__!=1; u32*a__=&obm[P][r][k__]; \
    if(P){ if(l__&&(w)&0x8000)*a__|=z__; else *a__&=~z__; } else { u32*b__=&obm[2][r][k__]; *a__&=~z__;*b__&=~z__; if(l__){ if((w)&0x8000)*b__|=z__; else *a__|=z__; } } }while(0)
#define OCX(c) do{ u32 z__=~(0x80000000u>>((c)&31)); obm[P][r][(c)>>5]&=z__; if(!P)obm[2][r][(c)>>5]&=z__; }while(0)      /* sale de la pantalla */
/* celdas animadas por imagen: en las zonas de engranajes giran 1000 a la vez; lo que no cabe queda para la siguiente, empezando por donde se dejo */
u16 presu=160; static s32 pres; static u32 pend[2]; static u16 rv[2][30]; static u8 prim[2];
static void cells(u32 P){
    u32(*cmk)[2]=crm[cur][P],pr=0; wep++;    /* pr: filas donde cambia alguna celda prioritaria */
    u8 nl[30],nr[30],nm[30]; const u16*nt=NT(P);
    for(u32 i=0;i<Hc;i++)nl[i]=255,nr[i]=0,cmk[i][0]=cmk[i][1]=0;
    for(u32 i=0;i<nsg[P];i++){ const struct seg*s=&sg[P][i]; u32 a=s->line>>3,b=(s->line+s->y1-s->y0-1)>>3,m=s->u>>3;
        u32 c0=s->S>>3,c1=(s->S+319)>>3;
        if(s->u&WIN)m=64+(s->y0>>3);
        for(;a<=b;a++,m++){ nm[a]=m<64||!(s->u&WIN)?m&63:m; if(c0<nl[a])nl[a]=c0; if(c1>nr[a])nr[a]=c1; } }
    pend[P]=0;
    if(drow[P])for(u32 i=0,r=prim[P]<Hc?prim[P]:0;i<Hc;i++,r=r+1<Hc?r+1:0)if((drow[P]>>r&1)&&wl[P][r]!=255){
        if(pres<=0){ if(!pend[P])prim[P]=r; pend[P]|=1u<<r; continue; }
        u32 c=wl[P][r],e=wr[P][r],vis=nl[r]!=255&&nm[r]<64&&smap[P][r]==nm[r],a=nl[r],b_=nr[r]; u16*t=tag[P][r],v0=rv[P][r]; const u16*row=nt+((u32)(nm[r]&63)<<6); u8*d=clean[P]+r*8*ROWB+8;
        for(;c<=e;c++){ u32 w=t[c]; if(!tchg[w&0x7ff]||w==NOTAG||(s16)(tver[w&0x7ff]-v0)<=0)continue;
            if(vis&&row[c&63]==w&&c>=a&&c<=b_){ put_cell(d+c,w,P); pres--; CMK(c); if(bigmem)OCU(c,w); if(w&0x8000)pr|=1u<<r; }
            else t[c]=NOTAG,smap[P][r]=255,vis=0; }
        rv[P][r]=gver; }
    for(u32 r=0;r<Hc;r++){
        if(nl[r]==wl[P][r]&&nr[r]==wr[P][r]&&nm[r]==smap[P][r]&&nm[r]<64&&rmin[P][nm[r]]==255&&nl[r]!=255){ cvis[P][r]=1; continue; }   /* nada nuevo */
        cvis[P][r]=nl[r]!=255; u16*tg=tag[P][r]; u8*o0=&wl[P][r],*o1=&wr[P][r];
        if(nl[r]==255){ if(smap[P][r]!=255&&(smap[P][r]>63||rmin[P][smap[P][r]]!=255))smap[P][r]=255; continue; }
        u32 m=nm[r],a=nl[r],b=nr[r]; const u16*row=nt+(m<<6); u32 cm=63; if(m>63){ cm=h32?31:63; row=(const u16*)(vram+((regs[3]&(h32?0x3e:0x3c))<<10))+(m-64)*(cm+1); }
        /* columnas que salen: su contenido deja de vigilarse */
        if(*o0!=255){ u32 c=*o0,e=*o1; for(;c<a&&c<=e;c++){tg[c]=NOTAG;OCX(c);} if(e>b)for(c=b+1>c?b+1:c;c<=e;c++){tg[c]=NOTAG;OCX(c);} }
        u32 all=smap[P][r]!=m||*o0==255||m>63;
        #define CHK(c) do{ u32 w_=row[(c)&cm]; if(tg[c]!=w_||w_==NOTAG){ draw_cell(clean[P]+r*8*ROWB+8+(c),w_,P); tg[c]=w_; trow[P][w_&0x7ff]|=1u<<r; if(bigmem)OCU(c,w_); { u32 z_=0x80000000u>>((c)&31),*h_=&hib[P][r][(c)>>5]; if((w_&0x8000)||(*h_&z_))pr|=1u<<r; if(w_&0x8000)*h_|=z_,rowhi[P][r]=1; else *h_&=~z_; } CMK(c); } }while(0)
        if(all){ for(u32 c=a;c<=b;c++)CHK(c); }
        else {
            for(u32 c=a;c<=b&&c<*o0;c++)CHK(c);
            for(u32 c=(u32)*o1+1>a?(u32)*o1+1:a;c<=b;c++)CHK(c);
            if(rmin[P][m]!=255){ for(u32 k=0;k<128;k+=64){ u32 x=rmin[P][m]+k,z=rmax[P][m]+k; if(x<a)x=a; if(z>b)z=b; for(;x<=z;x++)CHK(x); } }
        }
        if(smap[P][r]!=m){ smap[P][r]=m; pr|=1u<<r; const u32*h=hib[P][r]; rowhi[P][r]=(h[0]|h[1]|h[2]|h[3])!=0; if(rowhi[P][r]){ u32*w=hib[P][r],k=0; for(u32 c=0;c<BPR;c++)if((c<a||c>b)&&(w[c>>5]<<(c&31)>>31))w[c>>5]&=~(0x80000000u>>(c&31)); k=w[0]|w[1]|w[2]|w[3]; rowhi[P][r]=k!=0; } }
        *o0=a; *o1=b; }
    if(ntd[P]){ ntd[P]=0; for(u32 r=0;r<16;r++)((u32*)rmin[P])[r]=~0u,((u32*)rmax[P])[r]=0; }
    {   u32 any=0; for(u32 r=0;r<Hc;r++){ u32 z=cmk[r][0]|cmk[r][1]; any|=z; if(P&&(pr>>r&1))lok&=~(1u<<r),bok[r>>2]=0; } ncr[cur][P]=any!=0; } }

/* ---------------------------------------------------------------- BOBs
 * datos: mascara x4 planos, imagen, [imagen del plano A para la paleta 1] */
struct bob { struct bob*h,*an,*ap; u32 src; u16 attr,ver,fr; u8 ww,cls,lx,ty,th; u16 msz; u32 size; u8*d; u32 id; };       /* id: los huecos se reciclan, el puntero no identifica */
static u32 nbob; static struct bob*bobs,*bhash[256],*bfree,*bcur,ahead; static u8*ar0,*ar1,*arp;
static void memo_flush(void);
static void bob_flush(void){ memo_flush();
    for(int i=0;i<256;i++)bhash[i]=0; bfree=0; for(int i=nbob;i--;){bobs[i].h=bfree;bfree=&bobs[i];}
    ahead.an=ahead.ap=&ahead; bcur=&ahead; arp=ar0; }
#define BH(s,a) ((((s)>>5)^((s)>>11)^(a)*7)&255)
static void bob_kill(struct bob*b){
    if(b->src!=3){ struct bob**p=&bhash[BH(b->src,b->attr)]; while(*p!=b)p=&(*p)->h; *p=b->h; }      /* 3: mascaras sueltas, no estan en la tabla */
    b->ap->an=b->an; b->an->ap=b->ap; b->h=bfree; bfree=b; b->src=1; }    /* src=1: que memo no lo de por vivo */
static u32 alo[4],ahi[4];                    /* memoria de BOBs estrenada en las ultimas imagenes */
static struct bob*bob_new(u32 sz){
    int wr_=0;
    for(;;){
        if(arp+sz>ar1){ if(wr_++)return 0; arp=ar0; bcur=ahead.an; }
        struct bob*c=bcur; int ok=1;
        while(c!=&ahead&&c->d<arp+sz){ struct bob*n=c->an;
            if(c->fr==frame||(nc>2&&(u16)(frame-c->fr)<=2)){ arp=c->d+c->size; bcur=n; ok=0; break; }
            bob_kill(c); c=n; }
        if(!ok)continue;
        if(!bfree){ if(c==&ahead)c=ahead.an; if(c==&ahead||c->fr==frame)return 0; arp=c->d; bcur=c->an; bob_kill(c); if(arp+sz>ar1){continue;} bcur=arp<ar1?bcur:&ahead; continue; }
        static u32 serie; struct bob*b=bfree; bfree=b->h; b->id=++serie; b->d=arp; b->size=sz; b->an=c; b->ap=c->ap; c->ap->an=b; c->ap=b; bcur=c; { u32 f=frame&3; if((u32)arp<alo[f])alo[f]=(u32)arp; if((u32)arp+sz>ahi[f])ahi[f]=(u32)arp+sz; } arp+=sz; return b; } }
/* attr: bits 0-1 ancho, 2-3 alto, 4 hflip, 5 vflip, 6-7 paleta */
static struct bob*bob_get(u32 t,u32 at,u32 cls){
    u32 w=(at&3)+1,h=(at>>2&3)+1,n=w*h,b=tbase[t],i,v=0; at|=cls<<8;
    if(t+n>2048)return 0;
    for(i=1;i<n;i++)if(tbase[t+i]!=b)break;
    if(i<n){ gver++; for(i=0;i<n;i++)if(tbase[t+i]!=(u32)vram){own(t+i);tver[t+i]=gver;} b=(u32)vram; }
    u32 src=b+(t<<5); struct bob*o=bhash[BH(src,at)];
    for(;o;o=o->h)if(o->src==src&&o->attr==at){
        if(b==(u32)vram){ for(i=0;i<n;i++)if((s16)(tver[t+i]-o->ver)>0)break; if(i<n){ o->src=1; /* caduco */ struct bob**p=&bhash[BH(src,at)]; while(*p!=o)p=&(*p)->h; *p=o->h; struct bob**q=&bhash[BH(1u,at)]; o->h=*q;*q=o; o=0; break; } }
        o->fr=frame; return o; }
    (void)v;
    /* columnas de tiles vacias a los lados */
    u32 x0=0,x1=w; { u32 v_=at&16; 
        #define BLK(x) ({ u32 c_=(v_?w-1-(x):(x))*h,y_=0; while(y_<h&&tmask(t+c_+y_)==1)y_++; y_==h; })
        while(x1>x0&&BLK(x1-1))x1--; while(x1>x0+2&&BLK(x0)&&BLK(x0+1))x0+=2; if(x1==x0)x1=x0+1; }
    u32 w0=w; w=x1-x0;
    u32 ww=(w+1)>>1,rows=h*32,msz=ww*2*rows; o=bob_new(msz*(cls==1?3:2)); if(!o)return 0;
    o->src=src;o->attr=at;o->ver=gver;o->fr=frame;o->ww=ww;o->cls=cls;o->msz=msz;
    o->h=bhash[BH(src,at)];bhash[BH(src,at)]=o;
    u32 p=at>>6&3,hf=at&16,vf=at&32; const u32*T; u32 X=cls<2?3:cls-2;
    if(cls>=2){ u32 m=0; for(i=0;i<n;i++)m|=tmask(t+i); need(X,p,m); T=(hf?tf:tn)[X][p]; } else T=hf?tf3:tn3;
    u32 rb=ww*2,rm=0; o->lx=x0*8;              /* rm: filas con algo */
    for(u32 x=0;x<w;x++){ const u8*s=(const u8*)src+(hf?w0-1-x-x0:x+x0)*h*32; u8*d=o->d+x; s32 st=4;
        if(vf){s+=h*32-4;st=-4;}
        for(u32 y=h*8;y--;s+=st,d+=rb*4){
            u32 l=*(const u32*)s; u8*e=d+msz;
            if(l){ if(hf)l=((T[s[3]]<<2|T[s[2]])<<2|T[s[1]])<<2|T[s[0]]; else l=((T[s[0]]<<2|T[s[1]])<<2|T[s[2]])<<2|T[s[3]]; }
            u32 m=l|l>>16; m=(m|m>>8)&255; if(m)rm|=1u<<y;
            d[0]=m;d[rb]=m;d[rb*2]=m;d[rb*3]=m;
            e[0]=l>>24;e[rb]=l>>16;e[rb*2]=l>>8;e[rb*3]=l;
            if(cls==1){ e+=msz; e[0]=0;e[rb]=m;e[rb*2]=m;e[rb*3]=m; } } }
    {   u32 H=h*8,y0=0,y1=H; while(y0<H&&!(rm>>(H-1-y0)&1))y0++; while(y1>y0&&!(rm>>(H-y1)&1))y1--; o->ty=y0;o->th=y1-y0; }
    if(w&1){ u8*d=o->d+w; for(u32 k=(cls==1?3:2)*rows;k--;d+=rb)*d=0; }
    return o; }
static struct rect*srl0,*srl1; static u8 cala;            /* cala: el plano B ya esta bien, solo se abre hueco en el A */
static NI void bob_drawm(const struct bob*b,s32 x,s32 y,s32 c0,s32 c1,const u8*m){     /* m: mascara propia (sin las filas vacias) o 0 */
    y+=b->ty; s32 e=y+b->th,a=y>c0?y:c0; if(e>c1)e=c1; if(a>=e)return;
    if(pb[0].r>=srl0||pb[1].r>=srl1){dropped++;return;}
    u32 dl=0; bd.d=(u32)b->d+(u32)b->ty*b->ww*8; if(m){ dl=bd.d-(u32)m; bd.d=(u32)m; } bd.ww=b->ww; bd.x=x+b->lx+64; bd.y=y; bd.top=a; bd.bot=e;
    u32 sz=b->msz+dl; pb[0].s=sg[0]+sidx[0][a>>3]; pb[1].s=sg[1]+sidx[1][a>>3];
    switch(b->cls){
    case 0: bobp(pb,0x0bfa0000,0); bobp(pb+1,0x0fca0000,sz); break;
    case 1: bobp(pb,0x0fca0000,sz+b->msz); bobp(pb+1,0x0fca0000,sz); break;
    case 2: bobp(pb,0x0fca0000,sz); break;
    default:bobp(pb,0x0b0a0000,0); if(!cala)bobp(pb+1,0x0fca0000,sz); } }

static inline void bob_draw(const struct bob*b,s32 x,s32 y,s32 c0,s32 c1){ bob_drawm(b,x,y,c0,c1,0); }

/* ---------------------------------------------------------------- sprites */
struct spr { s16 x,y,c0,c1; u16 a; u8 sz,w,h,j; struct bob*f; };       /* j: f ya es su BOB, quiza de varios sprites unidos */
static struct spr sl[160]; static u16 nsl; static u8 hudn; static struct spr hs[24],ho[24]; static u8 hudo;
static NI void sat_walk(u32 ra,u32 rx,s32 c0,s32 c1){       /* Y y tamano de ra; X y dibujo de rx */
    const u16*s=(const u16*)(vram+((ra&0x7f)<<9)),*q=(const u16*)(vram+((rx&0x7f)<<9)); u32 i=0;
    for(int k=80;k--;){ const u16*e=s+i*4,*g=q+i*4; s32 y=(e[0]&1023)-128,x=(g[3]&511)-128+h32; u32 z=e[1]>>8&15;
        s32 h=((z&3)+1)*8,w=((z>>2)+1)*8;
        if(y<c1&&y+h>c0&&x<320&&x+w>0&&nsl<160){
            struct spr*d=&sl[nsl]; d->x=x;d->y=y;d->a=g[2];d->sz=z>>2|(z&3)<<2; d->c0=c0;d->c1=c1;d->w=w;d->h=h;d->j=0; nsl++;
            if(ytop&&y<ytop&&(g[2]&0x8000)&&hudn<24)hs[hudn++]=*d; }
        else if(ytop&&y<ytop&&y+h>0&&x<320&&x+w>0&&(g[2]&0x8000)&&hudn<24){ struct spr*d=&hs[hudn++]; d->x=x;d->y=y;d->a=g[2];d->sz=z>>2|(z&3)<<2; }
        i=e[1]&127; if(!i)break; } }
/* copia celdas macizas del fondo limpio (columnas c0..c1 del anillo, h lineas desde l) por encima de lo dibujado */
static void clcopy(u32 P,u32 c0,u32 c1,u32 l,u32 h){
    if(dqw>=dqlim){dropped++;return;} struct node*n=dqw++; u32 w0=(8+c0)&~1u,w=(((8+c1)&~1u)-w0)/2+1,of=l*ROWB+w0;
    n->con=0x07ca0000; n->wm=(c0&1?0x00ff0000u:0xffff0000u)|(c1&1?0xffff:0xff00); n->c=n->d=(u32)buf[P][back]+of; n->b=(u32)clean[P]+of; n->a=0;
    n->mc=n->mb=n->md=BPR-w*2; n->ma=0; n->size=(h*4)<<6|w; n->pad=0xffff; }
static inline u32 g32(const u32*h,s32 b){ if(b<0)return b<=-32?0:h[0]>>-b; u32 i=b>>5; b&=31; u32 v=i<4?h[i]<<b:0; if(b&&i<3)v|=h[i+1]>>(32-b); return v; }
/* que celdas del plano A caen en las lineas y..e: columnas desde la x de pantalla que corresponde a la celda c0 de un tramo con scroll S */
static void debajo(s32 y,s32 e,s32 S,s32 c0,u32*o){
    o[0]=o[1]=o[2]=o[3]=0;
    for(const struct seg*g=sg[0]+sidx[0][y>>3],*n=sg[0]+nsg[0];g<n&&g->y0<e;g++){ s32 a=y>g->y0?y:g->y0,b=e<g->y1?e:g->y1; if(a>=b)continue; a+=g->line-g->y0;b+=g->line-g->y0-1;
        s32 k=(s32)g->S-S,c=c0+(k>>3); for(s32 r=a>>3;r<=b>>3;r++){ for(s32 q=0;q<=((k&7)!=0);q++)for(u32 z=0;z<4;z++)o[z]|=g32(obm[z&2][r],c+q+(z&1)*32); } } }
static NI void hicells(u32 P,const struct spr*s){           /* celdas prioritarias por encima del sprite */
    s32 w=s->w,h=s->h;
    if(!slong[P])return;
    for(u32 i=sidx[P][s->y<0?0:s->y>>3];i<nsg[P];i++){ const struct seg*g=&sg[P][i];
        s32 a=s->y>g->y0?s->y:g->y0,e=s->y+h<g->y1?s->y+h:g->y1; if(g->y0>=s->y+h)break; if(a>=e||(nsg[P]>40&&g->y1-g->y0<4))continue;   /* con ondas linea a linea saldria carisimo */
        s32 x0=s->x<0?0:s->x,x1=s->x+w>320?320:s->x+w; u32 l0=(g->line+a-g->y0)>>3,l1=(g->line+e-1-g->y0)>>3;
        if(!(hirows[P]>>l0&((2u<<(l1-l0))-1)))continue;
        u32 pc0=0,pc1=0,pl=0,ph=0;                          /* tramo macizo pendiente: crece hacia abajo */
        for(u32 r=l0;r<=l1;r++)if(rowhi[P][r]){ s32 q0=-1; u32 ce=(g->S+x1-1)>>3;
            u32 la=g->line+a-g->y0,lb=g->line+e-g->y0; if(la<r*8)la=r*8; if(lb>r*8+8)lb=r*8+8;
            for(u32 c=(g->S+x0)>>3;c<=ce+1;c++){
                u32 t=0,k=0,m=0; if(c<=ce&&(hib[P][r][c>>5]<<(c&31)>>31)){ t=tag[P][r][c]; if((t&0x8000)&&(m=tmask(t&0x7ff))!=1)k=1; }
                if(k&&!P&&!(m&1)){ if(q0<0)q0=c; continue; }
                if(q0>=0){ if(ph&&pc0==(u32)q0&&pc1==c-1&&pl+ph==la)ph+=lb-la; else { if(ph)clcopy(P,pc0,pc1,pl,ph); pc0=q0;pc1=c-1;pl=la;ph=lb-la; } q0=-1; }
                if(!k)continue;
                struct bob*b=bob_get(t&0x7ff,(t>>7&0x30)|(t>>7&0xc0),P?3:2);
                if(b){ struct rect*q=pb[0].r; struct node*nd=dqw; bob_draw(b,(s32)(c<<3)-g->S,(s32)(r<<3)-g->line+g->y0,a,e); if(!P){ pb[0].r=q; for(struct node*o=nd;o<dqw;o++)o->pad=0x4000; } } } }   /* fuera del sprite deja lo mismo que habia: no hay que restaurar */
        if(ph)clcopy(P,pc0,pc1,pl,ph); } }

static struct memo { u16 a,at; u8 sz,cls; u16 ver; u32 src; struct bob*b; } memo[256];
static NI struct bob*spr_bob(const struct spr*s){
    u32 t=s->a&0x7ff,n=((s->sz&3)+1)*((s->sz>>2)+1); struct memo*q=&memo[(t^t>>8^s->a>>11)&255];
    if(q->a==s->a&&q->sz==s->sz&&q->b&&q->b->src==q->src&&q->b->attr==q->at&&(s16)(bver[t>>4]-q->ver)<=0&&(s16)(bver[(t+n-1)>>4]-q->ver)<=0){ q->b->fr=frame; return q->b; }
    u32 p=s->a>>13&3,cls=p; if(p==3&&shon){ u32 m=1; for(u32 i=0;i<n;i++)m|=tmask((t+i)&0x7ff); if(!(m&0x3ffe))return 0; }   /* operadores de luz */
    if(sdst[p]>1){ cls=sdst[p]; u32 X=cls-2,Y=X^1;
        if(p>1&&ncode[X]>=CAP(X)&&ncode[Y]+2<CAP(Y)){ u32 m=0; for(u32 i=0;i<n;i++)m|=tmask((t+i)&0x7ff); if(m&~(u32)have[X][p]&0xfffe)cls=sdst[p]=Y+2; } }   /* al plano con codigos libres */
    struct bob*b=bob_get(s->a&0x7ff,s->sz|(s->a>>7&0x30)|p<<6,cls);
    if(b){ q->a=s->a;q->sz=s->sz;q->b=b;q->src=b->src;q->at=b->attr;q->ver=gver; } return b; }
/* sprites contiguos que forman siempre la misma figura (hasta 64x64): se dibujan como uno. Se componen tras repetirse 8 veces: antes no compensa */
#define NFIG 128
static struct fig { u32 k[8]; u8 n,vez; struct bob*b; u32 id; } *fig; static struct spr sf[160]; static u16 nsf;
static inline struct bob*bobde(const struct spr*s){ return s->j?s->f:spr_bob(s); }
static NI struct bob*compone(const struct spr*p,u32 n,s32 X,s32 Y,u32 W,u32 H){      /* de atras adelante; datos: mascara, imagen y, en la clase 1, otra imagen */
    u32 ww=(W+15)>>4,rb=ww*2,cls=p->f->cls,ns=cls==1?3:2,msz=rb*4*H; struct bob*o=bob_new(msz*ns); if(!o)return 0;
    o->src=3;o->attr=0x7fff;o->fr=frame;o->ww=ww;o->cls=cls;o->msz=msz;o->lx=0; u32*z=(u32*)o->d; for(u32 i=msz*ns/4;i--;)*z++=0;
    u32 y0=H,y1=0;
    for(p+=n;n--;){ p--; const struct bob*b=p->f; if(!b->th)continue; s32 dx=p->x+b->lx-X; u32 dy=p->y+b->ty-Y; if(dy<y0)y0=dy; if(dy+b->th>y1)y1=dy+b->th;
        u32 pb_=b->ww*2; const u8*m=b->d+(u32)b->ty*pb_*4; u8*d=o->d+dy*rb*4;
        if(ww>2){ for(u32 l=(u32)b->th*4;l--;m+=pb_,d+=rb){ u32 M=b->ww==2?*(const u32*)m:(u32)*(const u16*)m<<16; if(!M)continue;
                #define PAR(v,h_,l_) u32 h_=dx<32?(v)>>dx:0,l_=dx==0?0:dx<32?(v)<<(32-dx):(v)>>(dx-32)
                PAR(M,mh,ml);
                for(u32 q=1;q<ns;q++){ const u8*i_=m+q*b->msz; u8*e=d+q*msz; u32 v=b->ww==2?*(const u32*)i_:(u32)*(const u16*)i_<<16; PAR(v,vh,vl);
                    *(u32*)e=(*(u32*)e&~mh)|vh; u16*t=(u16*)(e+4); t[0]=(t[0]&~(ml>>16))|vl>>16; if(ww==4)t[1]=(t[1]&~ml)|vl; }
                *(u32*)d|=mh; u16*t=(u16*)(d+4); t[0]|=ml>>16; if(ww==4)t[1]|=ml; }
            continue; }
        for(u32 l=(u32)b->th*4;l--;m+=pb_,d+=rb){ u32 M=b->ww==2?*(const u32*)m:(u32)*(const u16*)m<<16; if(!M)continue; M>>=dx;
            for(u32 q=1;q<ns;q++){ const u8*i_=m+q*b->msz; u8*e=d+q*msz; u32 v=(b->ww==2?*(const u32*)i_:(u32)*(const u16*)i_<<16)>>dx; if(ww==2)*(u32*)e=(*(u32*)e&~M)|v; else *(u16*)e=(*(u16*)e&~(M>>16))|v>>16; }
            if(ww==2)*(u32*)d|=M; else *(u16*)d|=M>>16; } }
    if(y1<y0)y0=y1=0; o->ty=y0;o->th=y1-y0; return o; }
static int conpri(s32 Y,s32 h){               /* hay decorado prioritario en esas filas? */
    u32 t=0; for(u32 P=0;P<2;P++)if(anyhi[P])for(u32 i=0;i<nsg[P];i++){ const struct seg*g=&sg[P][i]; s32 a=Y>g->y0?Y:g->y0,e=Y+h<g->y1?Y+h:g->y1; if(a>=e)continue;
        u32 l0=(g->line+a-g->y0)>>3,l1=(g->line+e-1-g->y0)>>3; t|=hirows[P]>>l0&((2u<<(l1-l0))-1); }
    return t!=0; }
static int ancho(const struct spr*s,s32 x0,s32 y0,s32 x1,s32 y1){      /* los recortes solo saben de 32 de ancho: mas, solo si no hay nada delante */
    if((s->a&0x8000)||nsg[0]+nsg[1]>=8||conpri(y0,y1-y0))return 0;
    for(u32 i=0;i<nsl;i++){ const struct spr*o=&sl[i]; if((o->a&0x8000)&&o->x<x1&&o->y<y1&&o->x+o->w>x0&&o->y+o->h>y0)return 0; }
    return 1; }
u16 uvez=8;
static NI void unir(int rec){
    nsf=0; for(u32 i=0;i<nsl;i++){ sl[i].f=spr_bob(&sl[i]); sl[i].j=1; }
    #define COST(w,h) (((((u32)(w)+15)>>4)+1)*(h))
    for(u32 i=0;i<nsl;){ const struct spr*s=&sl[i]; if(!s->f){i++;continue;}
        s32 x0=s->x,y0=s->y,x1=x0+s->w,y1=y0+s->h; u32 c=COST(s->w,s->h),j=i+1,h=s->f->id;
        for(;j<nsl&&j-i<8;j++){ const struct spr*o=&sl[j]; if((o->a^s->a)>>13||!o->f||o->f->cls!=s->f->cls||o->c0!=s->c0||o->c1!=s->c1)break;
            s32 X0=o->x<x0?o->x:x0,Y0=o->y<y0?o->y:y0,X1=o->x+o->w>x1?o->x+o->w:x1,Y1=o->y+o->h>y1?o->y+o->h:y1; if(X1-X0>64||Y1-Y0>64)break;
            u32 c2=COST(X1-X0,Y1-Y0); if(c2>c+COST(o->w,o->h)+16)break; if(X1-X0>32&&rec&&!ancho(s,X0,Y0,X1,Y1))break; x0=X0;y0=Y0;x1=X1;y1=Y1;c=c2; }
        if(j-i>1){ u32 n=j-i,k[8]; for(u32 q=0;q<n;q++){ const struct spr*o=&sl[i+q]; k[q]=o->f->id<<12^(u32)(o->x-x0)<<6^(u32)(o->y-y0); h=(h<<5|h>>27)^k[q]; }
            struct fig*g=&fig[(h^h>>7^h>>14^h>>21)&(NFIG-1)]; int ok=g->n==n; for(u32 q=0;ok&&q<n;q++)ok=g->k[q]==k[q];
            if(!ok){ g->n=n; for(u32 q=0;q<n;q++)g->k[q]=k[q]; g->b=0; g->vez=0; }
            else { if(g->b&&(g->b->src!=3||g->b->id!=g->id))g->b=0;
                if(g->vez<255)g->vez++; if(!g->b&&g->vez>=uvez&&(g->b=compone(&sl[i],n,x0,y0,x1-x0,y1-y0)))g->id=g->b->id; }
            if(g->b){ g->b->fr=frame; struct spr*d=&sf[nsf++]; *d=*s; d->x=x0;d->y=y0;d->w=x1-x0;d->h=y1-y0;d->f=g->b; i=j; continue; } }
        while(i<j)sf[nsf++]=sl[i++]; } }
static void draw_spr(const struct spr*s){ struct bob*b=bobde(s); if(b)bob_draw(b,s->x,s->y,s->c0,s->c1); }
/* sprites sin prioridad detras de decorado prioritario: la CPU recorta la mascara y se dibujan una sola vez */
static u8 (*opq)[8]; static u8 op2[256],rev8[256]; static u32 hisig; static u16 bsig;
static const u8*opac(u32 t){
    if(!opok[t]){ opok[t]=1; const u8*s=TSRC(t); u8*o=opq[t]; for(u32 y=0;y<8;y++,s+=4)o[y]=((op2[s[0]]<<2|op2[s[1]])<<2|op2[s[2]])<<2|op2[s[3]]; }
    return opq[t]; }
static NI void lineas(u32 r){
    u32 (*L)[BPR/4+1]=lop+r*8; lok|=1u<<r; lnz&=~(1u<<r); for(u32 k=0;k<8;k++)for(u32 i=0;i<=BPR/4;i++)L[k][i]=0;
    if(rowhi[1][r]&&wl[1][r]!=255)for(u32 c=wl[1][r],e=wr[1][r];c<=e;c++)if(hib[1][r][c>>5]<<(c&31)>>31){ u32 w=tag[1][r][c],t=w&0x7ff; if(!(w&0x8000)||tmask(t)==1)continue; const u8*o=opac(t); lnz|=1u<<r;
        for(u32 k=0;k<8;k++){ u32 v=o[w&0x1000?7-k:k]; ((u8*)L[k])[c]=w&0x800?rev8[v]:v; } } }
static u32 himask(s32 X,s32 Y,s32 W,s32 h,u32*H){           /* H: 32 pixeles por linea tapados por celdas prioritarias */
    u32 any=0; for(s32 i=0;i<h;i++)H[i]=0;
    s32 x0=X<0?0:X,x1=X+W>320?320:X+W,y0=Y<(s32)ytop?(s32)ytop:Y,y1=Y+h>224?224:Y+h; if(x0>=x1||y0>=y1)return 0;
    if(anyhi[1]&&nsg[1]>40){ s32 c=X>>5; u32 k=X&31; const u32*L=c<0?NW[10]+y0:NW[c]+y0,*R=NW[c+1]+y0; u32*q=H+(y0-Y);      /* niebla ya calculada, en coordenadas de pantalla */
        if(k)for(s32 n=y1-y0;n--;){ u32 v=*L++<<k|*R++>>(32-k); any|=v; *q++=v; } else for(s32 n=y1-y0;n--;){ u32 v=*L++; any|=v; *q++=v; } }
    for(u32 P=0;P<2;P++){ if(!anyhi[P])continue;
        for(u32 i=sidx[P][y0>>3];i<nsg[P];i++){ const struct seg*g=&sg[P][i]; if(g->y0>=y1)break;
            s32 a=y0>g->y0?y0:g->y0,e=y1<g->y1?y1:g->y1; if(a>=e)continue; u32 l=g->line+a-g->y0,le=g->line+e-g->y0;
            if(nsg[P]>40&&g->y1-g->y0<4)continue;          /* ya esta en W */
            u32 c0=(g->S+x0)>>3,c1=(g->S+x1-1)>>3; u32*q=H+(a-Y);
            while(l<le){ u32 r=l>>3,n=8-(l&7),f=l&7; if(n>le-l)n=le-l;
                if(rowhi[P][r])for(u32 c=c0;c<=c1;c++)if(hib[P][r][c>>5]<<(c&31)>>31){ u32 w=tag[P][r][c],t=w&0x7ff,m=tmsk[t]; if(!m)m=tmask(t); if(!(w&0x8000)||m==1)continue;
                    s32 px=(s32)(c<<3)-g->S-X; const u8*o=opac(t);
                    if(!(m&1)){ u32 v=px>=0?0xff000000u>>px:0xff000000u<<-px; for(u32 k=0;k<n;k++)q[k]|=v; }
                    else for(u32 k=0;k<n;k++){ u32 v=o[w&0x1000?7-f-k:f+k]; if(w&0x800)v=rev8[v]; v<<=24; q[k]|=px>=0?v>>px:v<<-px; }
                    any=1; }
                l+=n;q+=n; } } }
    return any; }
/* repone el fondo limpio alli donde el sprite tapaba a otro prioritario pero lo tapa el decorado */
static void mskcopy(const struct bob*b,s32 x,s32 y,s32 c0,s32 c1,const u8*m,u32 pls){
    s32 a0=y>c0?y:c0,e0=y+b->th<c1?y+b->th:c1; if(a0<0||a0>=e0)return;
    for(u32 P=0;P<2;P++)if(pls>>P&1)for(u32 i=sidx[P][a0>>3];i<nsg[P];i++){ const struct seg*g=&sg[P][i]; if(g->y0>=e0)break; s32 a=a0>g->y0?a0:g->y0,e=e0<g->y1?e0:g->y1; if(a>=e)continue;
        if(dqw>=dqlim){dropped++;return;} struct node*n=dqw++; u32 X=g->S+x+64,sh=X&15,w=b->ww+(sh!=0),of=(g->line+a-g->y0)*ROWB+(X>>4)*2;
        n->con=0x0fca0000|sh<<28; n->wm=sh?0xffff0000u:~0u; n->c=n->d=(u32)buf[P][back]+of; n->b=(u32)clean[P]+of; n->a=(u32)m+(a-y)*b->ww*8;
        n->mc=n->mb=n->md=BPR-w*2; n->ma=sh?-2:0; n->size=(e-a)<<8|w; n->pad=0; } }
static struct bob*newmask(const struct bob*b,const u32*M); static int samemask(const struct bob*o,const u32*M);
static NI void niebla(void){                    /* plano B prioritario con ondas linea a linea: la CPU hace la mascara por bloques de 32x32 */
    u32 o[4];
    for(u32 y=ytop;y<224;y+=32){ u32 any=0; for(u32 c=0;c<10;c++)for(u32*q=&NW[c][y],*e=q+32;q<e;){q[0]=q[1]=q[2]=q[3]=0;q+=4;}
        for(const struct seg*g=sg[1]+sidx[1][y>>3],*n=sg[1]+nsg[1];g<n&&g->y0<(s32)y+32;g++){ if(g->y1-g->y0>=4)continue;
            for(s32 a=g->y0>(s32)y?g->y0:y,b=g->y1<(s32)y+32?g->y1:y+32;a<b;a++){ u32 l=g->line+a-g->y0,k=g->S&31; if(!rowhi[1][l>>3])continue; if(!(lok>>(l>>3)&1))lineas(l>>3);
                const u32*L=lop[l]+(g->S>>5); u32*q=&NW[0][a],u=*L++; for(u32 x=10;x--;q+=256){ u32 t=*L++; any|=*q=k?u<<k|t>>(32-k):u; u=t; } } }
        if(!any)continue; debajo(y,y+32,0,0,o);
        for(u32 x=0,n;x<10;x+=n+1){                /* bloques seguidos: una sola tira */
            for(n=0;x+n<10;n++){ const u32*H=&NW[x+n][y],*e=H+32; if(!(((x+n)>>3?o[1]:o[0])<<((x+n)*4&31)>>28))break; any=0; while(H<e)any|=*H++; if(!any)break; }
            if(!n)continue;
            struct bob t={.cls=3,.ww=n*2,.th=32},*b=bob_new(n*4*4*32); if(!b)continue;
            b->src=3;b->attr=0x7fff;b->fr=frame;b->ww=n*2;b->th=32;
            for(u32 c=0;c<n;c++){ u32*d=(u32*)b->d+c; const u32*H=&NW[x+c][y]; for(u32 l=32;l--;d+=n*4){ u32 v=*H++; d[0]=v;d[n]=v;d[n*2]=v;d[n*3]=v; } }
            bob_drawm(&t,x*32,y,ytop,224,b->d); } } }
/* celdas prioritarias del plano B sobre el plano A sin prioridad: se abre hueco en A por bloques de 4x4 celdas del anillo B */
static void corte(u32 R,u32 C,s32 x,s32 y,s32 a,s32 e){
    struct blq*q=&bl[R][C]; u32 M=0x80000000u>>C;
    if(!(bok[R]&M)||(q->b&&(q->b->src!=3||q->b->id!=q->id))){ u32 H[32]; s32 y0=32,y1=0; bok[R]|=M;
        for(u32 k=0;k<32;k++){ u32 l=R*32+k; if(l<HL&&!(lok>>(l>>3)&1))lineas(l>>3); if((H[k]=l<HL?lop[l][C]:0)){ if(y0>(s32)k)y0=k; y1=k+1; } }
        struct bob t={.ww=2,.th=y1-y0}; struct bob*o=q->b; if(y1<=y0)o=0; else if(!o||o->src!=3||o->id!=q->id||o->ww!=2||o->th!=t.th||q->y0!=y0||!samemask(o,H+y0)){ o=newmask(&t,H+y0); if(!o)bok[R]&=~M; }
        q->b=o; q->y0=y0; if(o)q->id=o->id; }
    if(q->b){ struct bob t={.cls=3,.ww=2,.ty=q->y0,.th=q->b->th}; q->b->fr=frame; bob_drawm(&t,x,y,a,e,q->b->d); } }
static NI void cortes(void){
    for(u32 i=0;i<nsg[1];i++){ const struct seg*g=&sg[1][i]; if(nsg[1]>40&&g->y1-g->y0<4)continue; s32 c=g->S>>5<<2,d=g->line-g->y0;
        for(s32 y=g->y0,e;y<g->y1;y=e){ u32 R=(y+d)>>5,v[4][2],n[2]={0,0},h[2]={0,0}; e=((y+d)|31)+1-d; if(e>g->y1)e=g->y1;
            for(s32 r=(y+d)>>3;r<=(e+d-1)>>3;r++){ u32*V=v[r&3]; V[0]=V[1]=0; if(!rowhi[1][r])continue;
                u32 m0=g32(obm[1][r],c),m1=g32(obm[1][r],c+32)&0xfff00000u,o[4]; if(!(m0|m1))continue; s32 a=r*8-d,b=a+8; if(a<y)a=y; if(b>e)b=e;
                debajo(a,b,g->S,c,o); n[0]|=V[0]=m0&o[0]&~o[2]; n[1]|=V[1]=m1&o[1]&~o[3]; h[0]|=m0&o[2]; h[1]|=m1&o[3]; }
            for(u32 z=0;z<2;z++)for(u32 q=0;q<8;q++){ u32 f=0xf0000000u>>q*4; if(!(n[z]&f))continue; u32 C=c+z*32+q*4;
                if(!(h[z]&f)){ corte(R,C>>2,(s32)(C<<3)-g->S,(s32)(R<<5)-d,y,e); continue; }
                for(s32 r=(y+d)>>3;r<=(e+d-1)>>3;r++)for(u32 k=0;k<4;k++)if(v[r&3][z]<<(q*4+k)>>31){ u32 t=tag[1][r][C+k]; struct bob*b=bob_get(t&0x7ff,(t>>7&0x30)|(t>>7&0xc0),3); if(b)bob_draw(b,(s32)((C+k)<<3)-g->S,r*8-d,y,e); } } } } }
static struct lom { s16 x,y; u16 a; u8 sz,kind; u32 sig,bid,mid; struct bob*b,*m; } *lom;   /* kind: 0 sin tapar, 1 recortado, 2 tapado del todo */
static struct bob*newmask(const struct bob*b,const u32*M){
    struct bob*o=bob_new((u32)b->ww*8*b->th); if(!o)return 0;
    u32 at=0x7fff; o->src=3;o->attr=at;o->fr=frame;o->ww=b->ww;o->th=b->th;
    if(b->ww==2){ u32*d=(u32*)o->d; for(u32 y=b->th;y--;d+=4){ u32 v=*M++; d[0]=v;d[1]=v;d[2]=v;d[3]=v; } }
    else { u32*d=(u32*)o->d; for(u32 y=b->th;y--;d+=2){ u32 v=*M++; v=v>>16|(v&0xffff0000u); d[0]=v;d[1]=v; } }
    return o; }
static int samemask(const struct bob*o,const u32*M){
    u32 h=o->th; if(o->ww==2){ const u32*d=(const u32*)o->d; for(;h--;d+=4)if(*d!=*M++)return 0; }
    else { const u16*d=(const u16*)o->d; for(;h--;d+=4)if(*d!=*M++>>16)return 0; }
    return 1; }
static NI void draw_lo(const struct spr*s,int df){
    struct bob*b=bobde(s); if(!b)return; if(!b->th)return;
    s32 X=s->x+b->lx,Y=s->y+b->ty;
    if(!df&&nsg[0]+nsg[1]<8){
        if(!conpri(Y,b->th)){ bob_draw(b,s->x,s->y,s->c0,s->c1); return; } }                     /* sin decorado prioritario en esas filas */
    u32 hp=anyhi[0]?0:1; const struct seg*hg=&sg[hp][sidx[hp][s->y<(s32)ytop?ytop>>3:s->y>>3]]; u32 ix=(((s->x+hg->S)&511)^((s->y+hg->u-hg->y0)&511)*5^s->a*3^s->a>>9)&127; struct lom*q=&lom[ix]; u32 H[64],M[64];
    int hit=!df&&q->sig==hisig&&q->x==s->x&&q->y==s->y&&q->a==s->a&&q->sz==s->sz&&q->b==b&&q->bid==b->id&&(q->kind!=1||(q->m->src==3&&q->m->id==q->mid));
    if(!hit){ u32 any=himask(X,Y,b->ww*16,b->th,H),vis=0,tap=0;
        if(any){ const u8*d=b->d+(u32)b->ty*b->ww*8; for(u32 y=0;y<b->th;y++,d+=b->ww*8){ u32 v=b->ww==2?*(const u32*)d:(u32)*(const u16*)d<<16; M[y]=v&~H[y]; H[y]&=v; vis|=M[y]; tap|=H[y]; } }
        struct bob*pm=q->b==b&&q->a==s->a&&q->kind==1&&q->m&&q->m->src==3&&q->m->ww==b->ww&&q->m->th==b->th?q->m:0;
        q->sig=hisig;q->x=s->x;q->y=s->y;q->a=s->a;q->sz=s->sz;q->b=b;q->bid=b->id;q->m=0;
        if(!any||!tap)q->kind=0; else if(!vis)q->kind=2; else { q->kind=1; if(pm&&samemask(pm,M))q->m=pm; else q->m=newmask(b,M); if(!q->m){ q->sig=0; bob_draw(b,s->x,s->y,s->c0,s->c1); for(u32 P=2;P--;)if(anyhi[P])hicells(P,s); return; } }
        if(df&&tap){                             /* solo donde ya hay pintado un sprite prioritario de los de detras, y en los planos que toco */
            u32 K[64],pls=0; for(u32 y=0;y<b->th;y++)K[y]=0;
            for(const struct spr*o=s+1,*z=nsf?sf+nsf:sl+nsl;o<z;o++){ if(!(o->a&0x8000)||o->x>=X+b->ww*16||o->y>=Y+b->th||o->x+o->w<=X||o->y+o->h<=Y)continue;
                struct bob*q2=bobde(o); if(!q2||!q2->th)continue; s32 dx=o->x+q2->lx-X,dy=o->y+q2->ty-Y,r0=dy<0?0:dy,r1=dy+q2->th<b->th?dy+q2->th:b->th; if(dx>31||dx<-31||r0>=r1)continue;
                const u8*d=q2->d+(u32)(q2->ty+r0-dy)*q2->ww*8; u32 t=0;
                for(s32 y=r0;y<r1;y++,d+=q2->ww*8){ if(!H[y])continue; u32 v=q2->ww==2?*(const u32*)d:(u32)*(const u16*)d<<16; v=(dx>=0?v>>dx:v<<-dx)&H[y]; K[y]|=v; t|=v; }
                if(t)pls|=q2->cls==2?1:3; }
            if(pls){ s32 y0=0,y1=b->th; while(!K[y0])y0++; while(!K[y1-1])y1--; struct bob*k=newmask(b,K); s32 c0=Y+y0>s->c0?Y+y0:s->c0,c1=Y+y1<s->c1?Y+y1:s->c1; if(k&&c0<c1)mskcopy(b,X,Y,c0,c1,k->d,pls); } } }
    if(q->kind==2)return;
    if(q->m){ q->m->fr=frame; q->mid=q->m->id; }
    bob_drawm(b,s->x,s->y,s->c0,s->c1,q->kind?q->m->d:0); }
static void sprite_weights(u32 P,u32*wt){ for(u32 i=0;i<nsl;i++){ const struct spr*s=&sl[i]; u32 p=s->a>>13&3; if(sdst[p]!=P+2)continue;
        u32 t=s->a&0x7ff,n=((s->sz&3)+1)*((s->sz>>2)+1); u32*W=wt+(p<<4); for(;n--&&t<2048;t++){ const u8*q=TSRC(t); for(int k=0;k<32;k++){W[q[k]>>4]+=24;W[q[k]&15]+=24;} } } }
static void memo_flush(void){ for(u32 i=0;i<256;i++)memo[i].b=0; if(fig)for(u32 i=0;i<NFIG;i++)fig[i].n=0,fig[i].b=0; }
static NI void sprites(void){
    if(bigmem&&anyhi[1]&&nsg[1]>40){ u32 h=0; for(u32 r=0;r<Hc;r++)if(hirows[1]>>r&1){ if(!(lok>>r&1))lineas(r); h|=lnz>>r&1; } if(!h)anyhi[1]=0,hirows[1]=0; }     /* prioritarias, pero vacias */
    int rec=bigmem&&(anyhi[0]||anyhi[1]);
    if(rec){ u16 h=0; int mov=ncr[cur][0]||ncr[cur][1]; for(u32 P=0;P<2;P++){ if(nsg[P]>16)mov=1; else for(u32 i=0;i<nsg[P];i++){ const struct seg*g=&sg[P][i]; h=(h<<3|h>>13)^(g->S+g->line*7+g->y0*31); } } if(mov||h!=bsig){ hisig++; bsig=h; } }
    nsl=0;hudn=0; u32 split=0,r2=0; for(const u16*e=ev;e<evend;e+=3)if(e[1]==0x85){split=e[0]+1;r2=e[2];}
    if(split){ sat_walk(regs[5],regs[5],ytop,split); sat_walk(regs[5],r2,split,224); }
    else sat_walk(regs[5],regs[5],ytop,224);
    /* uno sin prioridad tapa a los prioritarios que van detras en la lista: se deja para la segunda pasada */
    if(rec&&anyhi[1]){ cala=1; cortes(); if(nsg[1]>40)niebla(); cala=0; }       /* celdas de B con prioridad sobre el plano A */
    static u8 df[160]; s32 last=-1; const struct spr*L=sl; s32 n=nsl; nsf=0; if(bigmem){ unir(rec); L=sf;n=nsf; } for(s32 i=n;i--;)if(L[i].a&0x8000){last=i;break;}
    for(s32 i=n;i--;){ const struct spr*s=&L[i]; df[i]=0; if(s->a&0x8000)continue;
        s32 x1=s->x+s->w,y1=s->y+s->h;
        for(s32 j=i+1;j<=last;j++){ const struct spr*o=&L[j]; if((o->a&0x8000)&&o->x<x1&&o->y<y1&&o->x+o->w>s->x&&o->y+o->h>s->y){ df[i]=1; break; } }
        if(!df[i]){ if(rec)draw_lo(s,0); else draw_spr(s); } }
    if(!rec)for(u32 P=2;P--;)if(anyhi[P])for(u32 i=0;i<(u32)n;i++)if(!(L[i].a&0x8000)&&!df[i])hicells(P,&L[i]);
    for(s32 i=n;i--;){ const struct spr*s=&L[i]; if(s->a&0x8000)draw_spr(s); else if(df[i]&&rec)draw_lo(s,1); else if(df[i]){ draw_spr(s); for(u32 P=2;P--;)if(anyhi[P])hicells(P,s); } } }

/* ---------------------------------------------------------------- plan de la imagen
 * El primer dibujo que cae en una zona lee el fondo de la copia limpia, y esa zona no hace falta restaurarla antes. */
#define NPL 72
struct box { u16 y0,y1,x0,x1; };
static struct box fb[2][NPL]; static u32 nfb[2],fcol[2][30];
static inline void boxof(struct box*b,u32 off,u32 size){ u32 l=off/ROWB,x=off-l*ROWB; b->y0=l;b->y1=l+(size>>8);b->x0=x;b->x1=x+(size&63)*2; }
#define CMASK(a,b) (((2u<<(((b)-1)>>2))-1)&~((1u<<((a)>>2))-1))
static NI void fresh(struct node*n,struct node*e,int plan){
    static struct box all[2][NPL]; static u32 col[2][30]; struct box*w[2]={all[0],all[1]}; u32 on=plan;
    for(u32 P=0;P<2;P++){ nfb[P]=0; if(!plan)continue; if(nsg[P]>40)w[P]=all[P]+NPL; else for(u32 i=0;i<30;i++)col[P][i]=fcol[P][i]=0; }      /* ondas linea a linea: trozos minimos, no compensa */
    if(w[0]==all[0]+NPL&&w[1]==all[1]+NPL)on=0;
    u32 lo0=(u32)buf[0][back],lo1=(u32)buf[1][back],wm=0,cb=0,ad=0; int first=1;
    for(;n<e;n++){ u32 c_=*(u32*)&n->mc,a_=*(u32*)&n->ma,t; int cel=n->pad==0xffff;
        t=cel?2:(!first&&n->wm==wm&&c_==cb&&a_==ad); wm=n->wm;cb=c_;ad=a_;first=0; u32 fr=n->pad; n->pad=t;
        if(!on||fr)continue;
        u32 d=n->d-lo0,P=0; if(d>=HL*ROWB){ d=n->d-lo1;P=1; }
        struct box*b=w[P]; if(b>=all[P]+NPL)continue; w[P]=b+1; boxof(b,d,n->size);
        u32 r0=b->y0>>3,r1=(b->y1-1)>>3,x0=b->x0,x1=b->x1,cm=CMASK(x0,x1),hit=0; u32*c=col[P]+r0;
        for(u32 r=r0;r<=r1;r++){ u32 o=*c; hit|=o&cm; *c++=o|cm; }
        int f=1;
        if(hit)for(const struct box*q=all[P];q<b;q++)if(q->x0<x1&&x0<q->x1&&q->y0<b->y1&&b->y0<q->y1){f=0;break;}
        if(f){ n->c+=(u32)clean[P]-(P?lo1:lo0); fb[P][nfb[P]++]=*b; u32*g=fcol[P]+r0; for(u32 r=r0;r<=r1;r++)*g++|=cm; } } }
static NI u32 uncover(u32 P,struct rect*r,u32 n){         /* quita de las restauraciones lo que tapan esos dibujos */
    struct rect*o=r; u32 nf=nfb[P]; if(!nf||n>120)return n; const struct box*f0=fb[P],*e=f0+nf,*hint=f0;
    for(struct rect*q=r;n--;q++){ struct box b; boxof(&b,q->off,q->size); int ch=0,dead=0;
        {   u32 cm=CMASK(b.x0,b.x1),h=0; for(u32 k=b.y0>>3,z=(b.y1-1)>>3;k<=z;k++)h|=fcol[P][k]&cm; if(!h){ if(o!=q)*o=*q; o++; continue; } }
        const struct box*f=hint;                    /* lo quieto repite sitio y orden: suele acertar a la primera */
        for(u32 k=nf;k--;f=f+1<e?f+1:f0){ if(f->x0>=b.x1||b.x0>=f->x1||f->y0>=b.y1||b.y0>=f->y1)continue;
            if(f->x0<=b.x0&&f->x1>=b.x1){ if(f->y0<=b.y0){ if(f->y1>=b.y1){dead=1;break;} b.y0=f->y1;ch=1; } else if(f->y1>=b.y1){ b.y1=f->y0;ch=1; } }
            else if(f->y0<=b.y0&&f->y1>=b.y1){ if(f->x0<=b.x0){ b.x0=f->x1;ch=1; } else if(f->x1>=b.x1){ b.x1=f->x0;ch=1; } } }
        if(dead){ hint=f+1<e?f+1:f0; continue; }
        *o=*q; if(ch){ o->off=b.y0*ROWB+b.x0; o->size=(b.y1-b.y0)<<8|(b.x1-b.x0)>>1; } o++; }
    return o-r; }

/* ---------------------------------------------------------------- lo que ya esta dibujado
 * De cada bufer se guarda que se dibujo. Lo que se repite en el mismo sitio y no toca nada que cambie ni se borra ni se repinta. */
#define KR 2
struct lg { u32 d,a,b,con,wm,cm; u16 size,old; u8 r0,r1,P,keep,nor,a0,a1,ax,x0,x1; };      /* r0..r1: filas de 1<<KR lineas; a0..a1, ax: lo que hay que repintar; keep: es igual que antes */
static u32 kb[2];                            /* primera columna visible de cada plano: las mascaras van por palabras desde ahi */
static inline u32 kmask(u32 P,s32 x0,s32 x1){ s32 b=kb[P],a=(x0-b)>>1,z=(x1-1-b)>>1; if(a<0)a=0; if(z<0)z=0; if(a>31)a=31; if(z>31)z=31; return ((2u<<z)-1)&~((1u<<a)-1); }
static struct lg*lgs[NB+1]; static u32 lgn[NB];
static NI void keep(u32 ncr_,struct rect**old,u32*no,int full){
    static u32 dm[2][60]; static u8 nada,pausa;            /* donde no se repite nada se deja de mirar un rato: old ya trae todo lo dibujado */
    if(pausa||nsg[0]>40||nsg[1]>40){ if(pausa)pausa--; lgn[back]=0; return; }
    struct lg*L=lgs[NB],*O=lgs[back]; lgs[NB]=O; lgs[back]=L; u32 on=full?0:lgn[back],n=dqw-dq,j=0,any=0; int ok=on!=0;
    u32 lo0=(u32)buf[0][back],lo1=(u32)buf[1][back];
    for(u32 P=0;P<2;P++){ u32 b=255; for(u32 i=0;i<nsg[P];i++)if(sg[P][i].S>>3<b)b=sg[P][i].S>>3; kb[P]=8+(b&~1u); }
    for(u32 i=0;i<on;i++)O[i].keep=0;
    if(ok)for(u32 r=0;r<60;r++)dm[0][r]=dm[1][r]=0;
    static u16 hd[64],nx[801];                   /* los de antes, por direccion de destino y en orden */
    #define HD(d) (((d)>>1^(d)>>7)&63)
    if(ok){ for(u32 i=0;i<64;i++)hd[i]=0xffff; for(u32 k=on;k--;){ u32 h=HD(O[k].d); nx[k]=hd[h]; hd[h]=k; } }
    struct lg*l=L; const struct node*q=dq;
    for(u32 i=0;i<n;i++,l++,q++){
        l->d=q->d;l->a=q->a;l->b=q->b;l->con=q->con;l->wm=q->wm;l->size=q->size;l->nor=q->pad!=0;l->keep=0;
        u32 d=q->d-lo0,P=0; if(d>=HL*ROWB){ d=q->d-lo1;P=1; } struct box b; boxof(&b,d,q->size); l->P=P;l->r0=b.y0>>KR;l->r1=(b.y1-1)>>KR;l->x0=b.x0;l->x1=b.x1;l->cm=kmask(P,b.x0,b.x1);
        if(!ok)continue;
        for(u32 k=hd[HD(l->d)],e=j+24;k<e;k=nx[k]){ if(k<j)continue; const struct lg*o=&O[k]; if(o->d==l->d&&o->size==l->size&&o->a==l->a&&o->b==l->b&&o->con==l->con&&o->wm==l->wm){
                u32 z=0; for(u32 g=0;g<3;g++){ u32 f=(frame-g)&3; if((l->b>=alo[f]&&l->b<ahi[f])||(l->a>=alo[f]&&l->a<ahi[f]))z=1; }
                if(!z){ l->keep=1;l->old=k;O[k].keep=1;l->a0=255;l->a1=0;l->ax=0;any++; } j=k+1; break; } }
        if(!l->keep)for(u32 r=l->r0;r<=l->r1;r++)dm[P][r]|=l->cm; }
    lgn[back]=n;
    struct rect*o[2]={old[0],old[1]}; u32 gana=0;
    if(any){
        for(u32 i=0;i<on;i++)if(!O[i].keep){ u32 m=kmask(O[i].P,O[i].x0,O[i].x1); for(u32 r=O[i].r0;r<=O[i].r1;r++)dm[O[i].P][r]|=m; }
        for(u32 i=0;i<ncr_;i++){ struct box b; boxof(&b,cr[i].off,cr[i].size); u32 m=kmask(cr[i].P,b.x0,b.x1); for(u32 r=b.y0>>KR;r<=(b.y1-1)>>KR;r++)dm[cr[i].P][r]|=m; }
        #define FILAS(a,b) (((2u<<((b)>>1))-1)&~((1u<<((a)>>1))-1))
        u32 v0=~0u,v1=~0u;                          /* filas (de dos en dos) cambiadas en la pasada anterior o en esta: lo demas no hace falta mirarlo */
        for(int ch=1;ch;){ ch=0; u32 w0=0,w1=0; l=L; for(u32 i=0;i<n;i++,l++)if(l->keep&&l->keep<3&&((l->P?v1|w1:v0|w0)&FILAS(l->r0,l->r1))){       /* crece hasta que lo repintado no toque nada mas */
                u32 h=0,cm=l->cm,*c=dm[l->P],r=l->r0,e=l->r1; while(r<=e&&!(c[r]&cm))r++; if(r>e)continue; while(!(c[e]&cm))e--;
                for(u32 k=r;k<=e;k++)h|=c[k]&cm;
                u32 x=31-__builtin_clz(h); if(l->a0<r)r=l->a0; if(l->a1>e)e=l->a1; if(l->ax>x)x=l->ax;
                if(r==l->a0&&e==l->a1&&x==l->ax)continue;
                l->a0=r;l->a1=e;l->ax=x; u32 m=cm&((2u<<x)-1),nv=0; if(r==l->r0&&e==l->r1&&m==cm)l->keep=3; for(;r<=e;r++)if(m&~c[r]){ c[r]|=m; nv|=1u<<(r>>1); } if(nv){ ch=1; if(l->P)w1|=nv; else w0|=nv; } } v0=w0;v1=w1; }
        struct node*w=dq; l=L;
        for(u32 i=0;i<n;i++,l++){ struct node*g=dq+i; if(l->keep&&l->a0==255){gana+=2;continue;}
            if(w!=g)*w=*g;
            if(l->keep&&l->keep<3){ gana++; u32 of=l->d-(l->P?lo1:lo0),y=of/ROWB,h=l->size>>8,wd=l->size&63,x=of-y*ROWB,y1=y+h,b0=l->a0<<KR,b1=(l->a1+1)<<KR,X=l->ax>30?999:kb[l->P]+(l->ax+1)*2; if(b0<y)b0=y; if(b1>y1)b1=y1;
                u32 nw=X<x+wd*2?(X-x+1)>>1:wd,dy=b0-y,qw=wd-nw;
                w->d+=dy*ROWB;w->c+=dy*ROWB; w->a+=(s32)dy*4*(s32)(wd*2+(s16)w->ma); w->b+=(s32)dy*4*(s32)(wd*2+(s16)w->mb);
                if(qw){ w->ma+=qw*2;w->mb+=qw*2;w->mc+=qw*2;w->md+=qw*2; w->wm=(w->wm&0xffff0000u)|((0xffffu<<(w->con>>28))&0xffff); }      /* A se enmascara antes de desplazar: lo que sale por la derecha entraria en la linea siguiente */
                w->size=(b1-b0)<<8|nw;
                if(!l->nor){ struct rect*r=o[l->P]++; r->off=w->d-(l->P?lo1:lo0);r->size=w->size;r->P=l->P;r->x=0; } }
            else if(l->keep)O[l->old].keep=0;
            w++; }
        dqw=w; }
    if(ok){ if(gana*3<n){ if(++nada>3)nada=0,pausa=60; } else nada=0; }
    if(!ok)return;
    l=O; for(u32 i=0;i<on;i++,l++)if(!l->keep&&!l->nor){ u32 P=l->P; struct rect*r=o[P]++; r->off=l->d-(P?lo1:lo0);r->size=l->size;r->P=P;r->x=0; }
    no[0]=o[0]-old[0];no[1]=o[1]-old[1]; }

/* ---------------------------------------------------------------- marcador (ventana) */
static u16 wtag[4][40]; static u32*hudf; static u16 hudd[4];     /* con fast se compone en hudf y se copian solo los bloques de 32x8 tocados */
static NI void hud_update(void){
    const u16*nt=(const u16*)(vram+0xb000); int ch=hudn!=hudo;
    for(u32 i=0;i<hudn&&!ch;i++)ch=hs[i].x!=ho[i].x||hs[i].y!=ho[i].y||hs[i].a!=ho[i].a||tchg[hs[i].a&0x7ff];
    if(ch)for(u32 i=0;i<hudo;i++)for(s32 y=ho[i].y>>3;y<=(ho[i].y+31)>>3;y++)for(s32 x=ho[i].x>>3;x<=(ho[i].x+31)>>3;x++)if(y>=0&&y<4&&x>=0&&x<40)wtag[y][x]=NOTAG;
    for(u32 r=0;r<4;r++)for(u32 c=0;c<40;c++){ u32 w=nt[r<<6|c]; if(wtag[r][c]!=w){ draw_cell((u8*)hudf+r*1536+8+c,w,2); wtag[r][c]=w; hudd[r]|=1<<((c+8)>>2); ch=1; } }
    if(!ch)return;
    for(s32 i=hudn;i--;){ const struct spr*s=&hs[i]; ho[i]=*s; u32 p=s->a>>13&3,w=(s->sz&3)+1,h=(s->sz>>2)+1;
        for(u32 X=0;X<w;X++)for(u32 Y=0;Y<h;Y++){ u32 t=(s->a+(s->a&0x800?w-1-X:X)*h+(s->a&0x1000?h-1-Y:Y))&0x7ff; need(2,p,tmask(t));
            if(s->y<ytop)trow[0][t]|=1u<<31;
            const u32*T=(s->a&0x800?tf:tn)[2][p]; const u8*q=TSRC(t);
            for(s32 k=0;k<8;k++){ s32 y=s->y+Y*8+k,x=s->x+X*8+64; if(y<0||y>=32||x<56||x>=384)continue;
                const u8*g=q+(s->a&0x1000?7-k:k)*4; u32 l=s->a&0x800?((T[g[3]]<<2|T[g[2]])<<2|T[g[1]])<<2|T[g[0]]:((T[g[0]]<<2|T[g[1]])<<2|T[g[2]])<<2|T[g[3]];
                u32 m=l|l>>16; m=(m|m>>8)&255; if(!m)continue; u32 sh=8-(x&7); u8*d=(u8*)hudf+y*192+(x>>3); hudd[y>>3]|=1<<(x>>5)|1<<((x+7)>>5);
                for(u32 z=0;z<4;z++,d+=48){ u32 v=(l>>(24-8*z)&255)<<sh,mm=m<<sh; d[0]=(d[0]&~(mm>>8))|v>>8; if(mm&255)d[1]=(d[1]&~mm)|v; } } } }
    hudo=hudn;
    for(u32 r=0;r<4;r++){ u32 m=hudd[r]; hudd[r]=0; for(u32 c=0;m;c++,m>>=1)if(m&1&&c<12&&(u8*)hudf!=hud){ const u32*a=hudf+r*384+c; u32*d=(u32*)hud+r*384+c; for(u32 k=32;k--;a+=12,d+=12)*d=*a; } } }

/* ---------------------------------------------------------------- copper */
u16 wpos=0xb2,wnop=0;
#define COPB 12288
static u8 *cop[NC],*copblank; static u16 colr[NCOL]; static u8 paln[NC]; static u16 lastbd; static u8 lastsh; static u16 pbuf[NC][NCOL]; static u16*cpw; static u16*cpe;
#define CML(l) do{*(u32*)cpw=(l);cpw+=2;}while(0)          /* de 32 en 32: el bus de la chip cuesta lo mismo */
#define CM(r,v) CML((u32)(r)<<16|(u16)(v))
static u8 cwr;                      /* ya se paso la linea 255: el copper solo compara 8 bits y hay que cruzarla aparte */
#define CWAIT(l,h) do{ u32 l_=(l)+vtop; if(l_>255&&!cwr){ cwr=1; CML(0xffdffffe); } CML((u32)(u16)(l_<<8|(h)|1)<<16|0xfffe); }while(0)
#define PALW(i) (18+((i)>>5)*66+2+((i)&31)*2+1)      /* palabra del color i en la lista */
static void cop_init(u8*c){
    cpw=(u16*)c;
    CM(0x1fc,3);CM(0x100,0x0211);CM(0x104,0x0224);CM(0x10c,0x0011);
    CM(0x08e,vtop<<8|0x81);CM(0x090,((vtop+224)&255)<<8|0xc1);CM(0x092,0x18);CM(0x094,0xb8);CM(0x102,0);
    for(u32 b=0;b<8;b++){ CM(0x106,b<<13|0x0c20); for(u32 i=0;i<32;i++)CM(0x180+i*2,0); } }
static u32 lineaddr(u32 P,const struct seg*s,u32 y){ return (u32)buf[P][back]+(s->line+y-s->y0)*ROWB+((s->S+((-s->S)&63))>>3); }
static void ptrs(u32 P,u32 a,u32 step){ for(s32 k=3;k>=0;k--){ u32 q=a+k*step,r=0xe0+(k*2+P)*4; CM(r,q>>16);CM(r+2,q); } }
struct lev { s16 y; s16 dl; s32 mod; u32 ptr,old; };
static struct lev lv[2][470];
static NI u32 levs(u32 P){
    struct lev*l=lv[P]; u32 n=nsg[P];
    for(u32 i=0;i<n;i++){ const struct seg*s=&sg[P][i]; s32 m=ROWB-48; u32 pt=0;
        if(i+1<n){ u32 a=lineaddr(P,s,s->y1-1)+48,b=lineaddr(P,s+1,s[1].y0); s32 d=b-a; if(d>32760||d<-32760)pt=b,m=0; else m=d; }
        l->y=s->y0; l->dl=(-s->S)&63; l->ptr=0;
        if(s->y1-s->y0>1){ l->mod=ROWB-48; l++; l->y=s->y1-1; l->dl=-1; l->ptr=0; }
        l->mod=m; l++;
        if(pt){ l[-1].ptr=pt; l[-1].old=lineaddr(P,s,s->y1-1)+48; } }
    l->y=1000; return l-lv[P]; }
static u16 pq[256*2+16]; static u16 npq,ipq;          /* cambios de paleta pendientes a media pantalla */
static NI void build_cop(void){
    u16*C=(u16*)cop[cb]; const u16*e=ev; u32 sh=regs[12]&8; static u16 cv[65];
    if(paldirty||(regs[7]&63)!=lastbd||sh!=lastsh){
        for(u32 i=0;i<64;i++){ u32 v=lut12[(cram[i]&0xeee)>>1]; colr[i]=sh?v>>1&0x777:v; } colr[64]=colr[regs[7]&63]; for(u32 a=0;a<15;a++){ u32 k=a?rep[2][a]:regs[7]&63; colr[65+a]=lut12[(cram[k]&0xeee)>>1]; } if(luz)for(u32 a=0;a<14;a++)colr[80+a]=lut12[(cram[a?rep[0][a]:regs[7]&63]&0xeee)>>1]; for(u32 i=0;i<NC;i++)paln[i]=1; lastbd=regs[7]&63; lastsh=sh; }
    int hp=0; for(const u16*q=ev;q<evend;q+=3)if(q[1]<64||q[1]==0x8c){hp=1;break;}
    if(paln[cb]){ u32 all=psrcn>>cb&1; paln[cb]=0; psrcn&=~(1<<cb); u16*o=pbuf[cb];
        for(u32 k=0;k<NCOL;k++)if(all||o[k]!=colr[k]){ u32 v=o[k]=colr[k]; for(u32 b=0;b<8;b++){ u32 m=pmask[k][b]; u16*q=C+PALW(b<<5); for(;m;m>>=1,q+=2)if(m&1)*q=v; } } }
    if(hp)for(u32 k=0;k<65;k++)cv[k]=colr[k];
    C[9]=vtop<<8|(0x81+h32); C[11]=((vtop+224)&255)<<8|(0xc1-h32); cwr=0;
    cpw=C+18+8*66; cpe=C+COPB/2-40;
    levs(0);levs(1); const struct lev*a=lv[0],*b=lv[1]; u32 da=0,db=0; npq=ipq=0;
    u16 c2[64]; if(hp)for(u32 i=0;i<64;i++)c2[i]=cram[i];
    u32 y=0;
    if(ytop){ ptrs(0,(u32)hud,48); ptrs(1,(u32)ones,0); CM(0x108,144);CM(0x10a,-48); CM(0x102,0);
        u32 pa=lineaddr(0,sg[0],ytop),pb=lineaddr(1,sg[1],ytop);
        CWAIT(ytop-1,wpos); if(wnop)CM(0x1fe,0);
        static const u8 o[8]={7,3,5,1,6,2,4,0};
        for(u32 i=0;i<8;i++){ u32 q=o[i],v=(q&1?pb:pa)+(q>>1)*BPR; CM(0xe0+q*4,v>>16);CM(0xe2+q*4,v); }
        y=ytop; }
    else { ptrs(0,lineaddr(0,sg[0],0),BPR); ptrs(1,lineaddr(1,sg[1],0),BPR); }
    int first=1; s32 hold=-1;
    while(cpw<cpe){
        s32 n=a->y<b->y?a->y:b->y;
        if(e<evend&&e[0]<n)n=e[0];
        if(ipq<npq&&hold+1<n)n=hold+1;
        if(n>=224)break;
        y=n; if(!first||!ytop){ if(y)CWAIT(y,ytop&&y==ytop?0x24:0x02); } first=0;
        u32 pt=0,pp=0,oa=0,ob=0; int c1=0;
        while(a->y==(s32)y){ if(a->dl>=0){da=a->dl;c1=1;} CM(0x108,a->mod); if(a->ptr)pt|=1,pp=a->ptr,oa=a->old; a++; }
        u32 pq2=0; while(b->y==(s32)y){ if(b->dl>=0){db=b->dl;c1=1;} CM(0x10a,b->mod); if(b->ptr)pt|=2,pq2=b->ptr,ob=b->old; b++; }
        if(c1)CM(0x102,(da&15)|(da>>4)<<10|(db&15)<<4|(db>>4)<<14);
        if(e<evend&&e[0]==y){ int ch=0;
            for(;e<evend&&e[0]==y;e+=3){ if(e[1]<64){c2[e[1]]=e[2];ch=1;} else if(e[1]==0x8c){sh=e[2]&8;ch=1;} }
            if(ch){ u32 M[8]={0,0,0,0,0,0,0,0}; npq=ipq=0;
                for(u32 k=0;k<65;k++){ u32 v=lut12[(c2[k==64?regs[7]&63:k]&0xeee)>>1]; if(sh)v=v>>1&0x777; if(cv[k]!=v){ cv[k]=v; for(u32 b=0;b<8;b++)M[b]|=pmask[k][b]; } }
                for(u32 b=0;b<8;b++){ u32 m=M[b]; if(!m)continue; pq[npq++]=0x106;pq[npq++]=b<<13|0x0c20; for(u32 i=0;m;m>>=1,i++)if(m&1){ pq[npq++]=0x180+i*2;pq[npq++]=cv[psrc[b<<5|i]]; } } } }
        if(ipq<npq){ u32 k=0; while(ipq<npq&&k<(pt?20:34)){ CML(*(u32*)&pq[ipq]);ipq+=2;k++; } hold=y; }
        if(pt){ CWAIT(y,pt==3?wpos:0xba);          /* un solo plano: hay tiempo de esperar a la ultima lectura */ if(wnop)CM(0x1fe,0); static const u8 o[8]={7,3,5,1,6,2,4,0}; const u16*c0=cpw;
            for(u32 i=0;i<8;i++){ u32 q=o[i]; if(!(pt>>(q&1)&1))continue; if(cpw-c0>=20&&!cwr&&y+vtop==255){ cwr=1; CML(0xffdffffe); }   /* la recarga acaba ya en la linea 256 */ u32 v=(q&1?pq2:pp)+(q>>1)*BPR; if((((q&1?ob:oa)+(q>>1)*BPR)^v)>>16)CM(0xe0+q*4,v>>16);CM(0xe2+q*4,v); } }
    }
    *cpw++=0xffff;*cpw++=0xfffe; }

/* ---------------------------------------------------------------- cuadro */
extern u8 _end[];
COLD static u8*pools(u8*p){                      /* listas y caches: en fast si la hay, si no en chip */
    u32 F=bigmem; nbob=F?1500:200; bobs=(void*)p;p+=(nbob*sizeof(struct bob)+3)&~3;
    cr=(void*)p;p+=NCR*sizeof(struct rect); if(F){ hudf=(void*)p;p+=6144; for(u32 i=0;i<=NB;i++){ lgs[i]=(void*)p;p+=801*sizeof(struct lg); } opq=(void*)p;p+=2048*8; wmap=(void*)p;for(u32 i=0;i<256;i++)wmap[i].ep=0,wmap[i].w=0xffff,wmap[i].e=0;p+=256*sizeof*wmap; lom=(void*)p;for(u32 i=0;i<128;i++)lom[i].b=0,lom[i].m=0,lom[i].sig=0;p+=128*sizeof*lom; lop=(void*)p;p+=232*sizeof*lop; NW=(void*)p;p+=11*1024; for(u32 i=0;i<256;i++)NW[10][i]=0; fig=(void*)p;p+=NFIG*sizeof*fig; bl=(void*)p; for(u32 i=0;i<8;i++)for(u32 k=0;k<BPR/4;k++)bl[i][k].b=0; p+=8*sizeof*bl; }
    u32 n=F?1000:100; bq=(void*)p;p+=n*sizeof(struct node); bq_lim=p; dqn=F?800:120; for(u32 i=0;i<(F?NC:2);i++){ dqb[i]=(void*)p;p+=(dqn+1)*sizeof(struct node); }
    nrect=F?1000:80; for(u32 i=0;i<2*(NB+1);i++){ if(!F&&i>>1>1&&i>>1<NB)continue; sr[i>>1][i&1]=(void*)p;p+=(nrect+232)*sizeof(struct rect); }
    n=F?1024:64; ntcm=n-1; tcache=(void*)p; for(u32 i=0;i<n;i++)tcache[i].src=0; p+=n*sizeof(struct tcent);
    return p; }
COLD static void layout(void){ nb=bigmem&&ytop?3:2; nc=nb>2?NC:2; cb=0; medio=medop&&nb>2; reten=2; ultimo=vblcnt-2; pacing=nb>2?120:0; back=cur=0;                   /* reparte la memoria chip segun haya marcador o no */
    Hc=ytop?26:bigmem?29:28; HL=Hc*8; u8*p=(u8*)(((u32)chiplo+15)&~7); u32 sz=HL*ROWB;
    for(u32 i=0;i<nc;i++){cop[i]=p;p+=COPB;} copblank=p;p+=64; ones=p;p+=48; hud=p;p+=48*4*32;
    p+=64; for(u32 P=0;P<2;P++){ clean[P]=p;p+=sz; for(u32 i=0;i<nb;i++){buf[P][i]=p;p+=sz;} }
    ar0=p; ar1=chiphi-SNDCHIP;
    for(u32 i=0;i<12;i++)((u32*)ones)[i]=~0u;
    if(!bigmem)hudf=(u32*)hud; for(u32 i=0;i<1536;i++)((u32*)hud)[i]=hudf[i]=0;
    for(u32 i=0;i<nc;i++)cop_init(cop[i]); for(u32 i=0;i<nb;i++)srn[i][0]=srn[i][1]=0; for(u32 i=0;i<NC;i++)paln[i]=1; psrcn=15; paldirty=1;
    cpw=(u16*)copblank; CM(0x100,0x0201);CM(0x106,0x0c20);CM(0x180,0);*cpw++=0xffff;*cpw++=0xfffe; }
static u8 wantreset=7;                       /* bits: planos A, B y marcador por rehacer */
static u32 palerr(u32 P,u32 p){                /* peor error si llegaran a usarse los 15 colores de la paleta */
    u32 e[16],w=0,k=0; for(u32 c=1;c<16;c++){ u32 b=~0u; for(u32 j=1;j<=ncode[P];j++){ u32 d=dist(p<<4|c,rep[P][LK(P,j)]); if(d<b)b=d; } e[c]=b; }
    for(u32 n=CAP(P)-ncode[P]+1;n--;){ k=1; for(u32 c=2;c<16;c++)if(e[c]>e[k])k=c; w=e[k]; e[k]=0; }      /* los huecos libres absorben los peores */
    return w; }
#define TOL 40                               /* error de color que ya se nota */
static u8 enA[4];
static void reset_planes(void){
    u32 w=wantreset; wantreset=0; if(w==7)hold[0]=hold[1]=hold[2]=30;
    if((w&3)==3){ ntc=0; for(u32 i=0;i<2048;i++)tchg[i]=0; anychg=0; drow[0]=drow[1]=0; for(u32 r=0;r<30;r++)rv[0][r]=rv[1][r]=gver; gver++; }
    for(u32 P=0;P<2;P++)if(w>>P&1){
        for(u32 r=0;r<30;r++){ wl[P][r]=255;wr[P][r]=0;smap[P][r]=255;rowhi[P][r]=0; for(u32 k=0;k<4;k++){hib[P][r][k]=0;obm[P][r][k]=0;if(!P)obm[2][r][k]=0;} u32*t=(u32*)tag[P][r]; for(u32 c=0;c<BPR/2;c++)t[c]=NOTAG<<16|NOTAG; }
        Up[P]=vsram[P]&511; for(u32 i=0;i<2048;i++)trow[P][i]=0; for(u32 k=0;k<NB;k++)ncr[k][0]=ncr[k][1]=0; nfull=nb; }
    if(!(w&3))nfull=nb;                          /* el trabajo se hace en un bufer de dibujo */
    if(w&4){ for(u32 r=0;r<4;r++)for(u32 c=0;c<40;c++)wtag[r][c]=NOTAG; hudo=0; }
    for(u32 n=w==7?2:1;n--;){                    /* pantalla nueva: el reparto de sprites necesita los colores de esta, no de la anterior */
    if(w==7){ reten=2;gracia=60; u32 z=*(volatile u16*)(gram+0xfb2a); enA[2]=enA[3]=0; sdst[1]=bigmem&&!SUELTA&&z==25?2:1; }      /* 2-6: los zombis son de la paleta 1. En las demas no se gana o se pierde color */
    if(w&3)for(u32 p=2;p<4;p++)if(!enA[p]){ u32 A=have[0][p]&0xfffe,B=have[1][p]&0xfffe; if(A|B)sdst[p]=(B&&(!A||(B&~A)))&&!(A&~B)?3:A?2:3; }
    for(u32 P=0;P<3;P++)if(w>>P&1){ recode_plane(P,buf[w&1?0:1][back]); tcep[P]++; lastrec[P]=vblcnt; errbase[P]=colerr(P); } }
    if(w==7&&bigmem&&!SUELTA)for(u32 p=2;p<4;p++)if(sdst[p]==3){      /* en el plano A los sprites cuestan la mitad: van alli si los colores aguantan */
        u32 e=errbase[0]>errbase[1]?errbase[0]:errbase[1],f=palerr(1,p); sdst[p]=2;
        for(u32 P=0;P<2;P++){ recode_plane(P,buf[0][back]); errbase[P]=colerr(P); }
        u32 q=errbase[0]>errbase[1]?errbase[0]:errbase[1]; if(q<=(e>TOL?e:TOL)&&palerr(0,p)<=(f>TOL?f:TOL)){enA[p]=1;continue;}
        sdst[p]=3; for(u32 P=0;P<2;P++){ recode_plane(P,buf[0][back]); errbase[P]=colerr(P); } }
    if(w==7&&sdst[1]==2&&(errbase[0]>TOL||errbase[1]>TOL)){ sdst[1]=1; for(u32 P=0;P<2;P++){ recode_plane(P,buf[0][back]); errbase[P]=colerr(P); } }
    psrc_build(); if(w&3)bob_flush(); lack=0; }
static u32 worse(void){                      /* planos cuyos colores fundidos ya no se parecen */
    static u8 chk; if(paldirty)chk=1; if(!chk&&!lack)return 0;
    u32 w=lack,m=0; if(chk)for(u32 P=0;P<3;P++)if(colerr(P)>errbase[P]+24)w|=1<<P;
    for(u32 P=0;P<3;P++)if((u16)(vblcnt-lastrec[P])<(h32&&hold[P]==30?8:hold[P]))m|=1<<P;
    chk=(w&m)!=0;                               /* demasiado pronto: se vuelve a mirar */
    w&=~m; for(u32 P=0;P<3;P++)if(w>>P&1){ if((u16)(vblcnt-lastrec[P])<hold[P]*3)hold[P]=hold[P]<(!SUELTA?900:60)?hold[P]*2:hold[P]; else hold[P]=30; }
    return w; }
static u8 lzn;
static NI u32 luzrest(struct rect*r,u8*D){     /* filas de haces cambiadas en las ultimas nb imagenes: solo hace falta copiar un bitplano */
    u32 m=0,n=0; for(u32 k=0;k<nb;k++)m|=lzr[k]; u32 x=8+(sg[1][0].S>>3&~1u);
    for(u32 q=0;q<24&&n<20;q++)if(m>>q&1){ u32 a=q; while(q<24&&(m>>q&1))q++; u32 h=(q-a)*8,of=a*8*ROWB+x; struct node z; z.con=0x09f00000;z.wm=~0u; z.a=(u32)clean[1]+of+3*BPR;z.d=(u32)D+of+3*BPR; z.ma=z.md=ROWB-42;z.size=h<<6|21;z.pad=3; nodeput(&z);
            r->P=1;r->off=of;r->size=(h*4)<<6|21;r++;n++; }
    prest=0; return n; }
extern void sint_tabs(void);
COLD void engine_init(void){
    sint_tabs();
    for(u32 i=0;i<16;i++){ u32 v=0,s=0; for(int k=0;k<4;k++)if(i>>k&1)v|=1u<<(24-8*k),s|=1<<(2*k); sp2[i]=v;spr4[i]=s; }
    for(u32 i=0;i<256;i++){ tn3[i]=sp2[i>>4]<<1|sp2[i&15]; tf3[i]=sp2[i&15]<<1|sp2[i>>4]; }
    for(u32 i=0;i<256;i++){ op2[i]=(i>>4?2:0)|(i&15?1:0); u32 r=0; for(u32 k=0;k<8;k++)r=r<<1|(i>>k&1); rev8[i]=r; }
    static const u8 L[8]={0,2,4,6,9,11,13,15};
    for(u32 i=0;i<0x800;i++)lut12[i]=L[i&7]<<8|L[i>>4&7]<<4|L[i>>8&7];
    for(u32 i=0;i<2048;i++)tbase[i]=(u32)vram;
    for(u32 P=0;P<2;P++)for(u32 r=0;r<64;r++)rmin[P][r]=255;
    if(bigmem)pools(_end); else chiplo=pools((u8*)(((u32)chiplo+3)&~3));
    bq_rd=bq_wr=(u8*)bq; evend=evp=ev; ytop=32; vtop=pal50?60:30; layout(); bob_flush();
    REG(0x1dc)=pal50?0x20:0; REGL(0x80)=(u32)copblank; REG(0x88)=0; REG(0x40)=0; }
static NI void hints(void){
    evp=ev; if((regs[0]&0x10)){ u32 l=regs[10]; u16 k=regs[10];
        flush_code();
        while(l<224&&evp<ev+3*1300){ curline=l; u32 nx=l+regs[10]+1; run_hint(); if(gram[0xaa00]==0x4e&&gram[0xaa01]==0x73)break; l=nx; }
        regs[10]=k; }
    evend=evp; }
#define IDLE() do{ while(blt_run); nflip=0; fdone[0]=fdone[1]=fdone[2]=0; }while(0)
/* F1 las maximas, F2 25/30 fijas, F3 50 Hz, F4 60 Hz: read_pad apunta la tecla y aqui, entre dos imagenes, se aplica */
static u8 pide;
COLD static void modos(void){
    u32 p=pide; pide=0;
    if(p&3){ u8 m=p&2?255:0; if(m!=medop){ medop=m; reten=2; ultimo=vblcnt-2; medio=m&&nb>2; } }
    if(p&12){ u8 h=p&4?255:0; if(h!=pal50){
        IDLE(); REGL(0x80)=(u32)copblank; REG(0x88)=0;
        u16 v=vblcnt; while(vblcnt==v);                /* al empezar un cuadro: esa linea existe en los dos modos */
        pal50=h; REG(0x1dc)=h?0x20:0; vtop=h?60:30; layout(); wantreset=7; } } }
void render(void){
    if(pide)modos();
    if(!(regs[1]&0x40)){ if(!blank){ blank=1; IDLE(); REGL(0x80)=(u32)copblank; REG(0x88)=0; } wantreset=7; return; }
    if(nflip>=nc-1)return;
    u32 yt=(regs[17]==0&&regs[18]==4)?32:0;
    if(yt!=ytop){ IDLE(); ytop=yt; REGL(0x80)=(u32)copblank; REG(0x88)=0; layout(); wantreset=7; }
    h32=regs[12]&1?0:32;
    hints();
    wt=0;wy=224; if(!ytop){ if(regs[18]&0x80)wy=(regs[18]&31)*8; else wt=(regs[18]&31)*8;
        for(const u16*e=ev;e<evend;e+=3)if(e[1]==0x92&&e[2]&0x80){ u32 l=(e[2]&31)*8; if(l<=e[0])l=(e[0]+8)&~7; if(l<wy)wy=l; }
        if(wy>224)wy=224; if(wt>wy)wt=0; }
    {   static u8 pinta; int l=haces(); if(l!=2&&l==luz)l=0; else { if((l!=0)!=luz)wantreset=7; luz=l!=0; pinta=1; } if(!luz)pinta=0; lzn=pinta; pinta=0; }
    if(!wantreset)wantreset=worse();
    int wantreset_=(wantreset&3)!=0; if(wantreset){ while(blt_run); reset_planes(); }
    if(wantreset_==1&&luz)lzn=1;
    segs(0); if(++cur>=nb)cur=0;
    if(luz){ luzseg(lzn); if(lzn)nfull=nb; } else segs(1);
    { u32 z=*(volatile u16*)(gram+0xfb2a); pres=(z-41<13||z==24)&&!SUELTA&&!nfull?presu:65535; } cells(0); if(!luz)cells(1); else ncr[cur][1]=0; if(tqm)tflush();
    anyhi[0]=anyhi[1]=0;
    for(u32 P=0;P<2;P++){ u32 h=0; for(u32 r=Hc;r--;)h=h<<1|(rowhi[P][r]&&cvis[P][r]); hirows[P]=h; anyhi[P]=h!=0; }
    u8*D[2]={buf[0][back],buf[1][back]}; u32 ncc=0; alo[frame&3]=~0u;ahi[frame&3]=0;
    {
        /* el bufer aun se esta viendo: se deja todo encolado tras una barrera que el blitter pasa en el proximo cambio de imagen */
        struct node w; w.pad=0; __asm__ volatile("move.w #0x2700,%%sr":::"memory"); if(nflip>=nb-1){ w.pad=7; *(u16*)&w.con=shown+nflip-nb+2; } __asm__ volatile("move.w #0x2000,%%sr":::"memory"); if(w.pad)nodeput(&w);
        if(!nfull){ prest=0; ncc=changes(cr); restl(cr,ncc,clean,D); if(luz)ncc+=luzrest(cr+ncc,D[1]); } }       /* asi el blitter trabaja mientras se preparan los sprites */
    struct rect*old[2]={sr[back][0],sr[back][1]}; u32 no[2]={srn[back][0],srn[back][1]};
    for(u32 P=0;P<2;P++){ struct rect*t=sr[NB][P]; sr[NB][P]=sr[back][P]; sr[back][P]=t; }      /* la lista vieja aun hace falta para el plan */
    for(u32 P=0;P<2;P++){ pb[P].s=sg[P];pb[P].e=sg[P]+nsg[P];pb[P].buf=buf[P][back];pb[P].r=sr[back][P];pb[P].P=P<<8; }
    srl0=sr[back][0]+nrect; srl1=sr[back][1]+nrect; dqw=dq=dqb[cb]; dqlim=dq+dqn;
    shon=(regs[12]&8)!=0; for(const u16*e=ev;e<evend;e+=3)if(e[1]==0x8c&&e[2]&8)shon=1;
    sprites();
    for(u32 P=0;P<2;P++)srn[back][P]=pb[P].r-sr[back][P];
    {   int full=nfull!=0; if(bigmem)keep(ncc,old,no,full);
        fresh(dq,dqw,blt_run);          /* blitter ya parado: manda la CPU, no compensa planificar */

        if(full){ nfull--; struct rect r[2]={{0,(u16)(HL*4<<6|(BPR/2)),0,0},{0,(u16)(HL*4<<6|(BPR/2)),1,0}}; restl(r,2,clean,D); }
        else for(u32 P=0;P<2;P++){ no[P]=uncover(P,old[P],no[P]); restl(old[P],fuse(old[P],no[P]),clean,D); }
        if(dqw>dq){ dqw[-1].pad+=8; struct node j; j.con=(u32)dq; j.pad=6; prest=0; nodeput(&j); } }        /* la cola salta a la lista: no se copia */
    if(ytop)hud_update();
    if(anychg){ if(!(pend[0]|pend[1])){ while(ntc)tchg[tcl[--ntc]]=0; anychg=0; for(u32 r=0;r<30;r++)rv[0][r]=rv[1][r]=gver; } drow[0]=pend[0];drow[1]=pend[1]; gver++; }
    build_cop(); paldirty=0; blank=0;
    __asm__ volatile("move.w #0x2700,%%sr":::"memory");
    fcop[nflip]=cop[cb]; fmark[nflip]=bq_wr; fdone[nflip]=!blt_run; fage[nflip]=stepv; nflip++;
    __asm__ volatile("move.w #0x2000,%%sr":::"memory"); if(++back>=nb)back=0; if(++cb>=nc)cb=0; frame++; }

/* ---------------------------------------------------------------- mandos: SACBRLDU */
COLD u32 read_pad(void){
    static const u8 km[][2]={{0x4c,1},{0x4d,2},{0x4f,4},{0x4e,8},{0x32,0x10},{0x33,0x20},{0x40,0x20},{0x31,0x40},{0x44,0x80},{0x43,0x80},{0x45,0x80},
        {0x3e,1},{0x1e,2},{0x2d,4},{0x2f,8}};
    for(u32 i=0;i<4;i++)if(keymap[0x50+i])pide=(pide&(i<2?12:3))|1<<i;
    u32 r=0; for(u32 i=0;i<sizeof km/2;i++)if(keymap[km[i][0]])r|=km[i][1];
    u32 j=REG(0x0c); if(j&0x200)r|=4; if(j&2)r|=8; if((j>>9^j>>8)&1)r|=1; if((j>>1^j)&1)r|=2;
    volatile u8*pra=(u8*)0xbfe001,*ddr=(u8*)0xbfe201; if(!(*pra&0x80))r|=0x40;                 /* A latigo, B salto, C arma especial */
    u32 pt=REG(0x16); if(!(pt&0x4000))r|=0x10; if(!(pt&0x1000))r|=0x20;     /* botones 2 y 3 */
    /* mando de CD32: 7 botones por registro de desplazamiento; si no lo hay solo se busca de vez en cuando (la CIA es lenta) */
    static u8 cd32,tk; if(!cd32&&(++tk&15))return r;
    *ddr|=0x80; *pra&=0x7f; REG(0x34)=0x6f00; for(int i=0;i<8;i++)(void)*pra;
    u32 b=0; for(int i=0;i<9;i++){ (void)*pra;(void)*pra; if(REG(0x16)&0x4000)b|=1<<i; *pra|=0x80; (void)*pra; *pra&=0x7f; }
    *ddr&=0x7f; REG(0x34)=0xff00;
    cd32=(b&0x180)==0x100; if(cd32){ b=~b; r&=~0x70u; if(b&2)r|=0x40; if(b&1)r|=0x10; if(b&12)r|=0x20; if(b&0x40)r|=0x80; }
    return r; }
