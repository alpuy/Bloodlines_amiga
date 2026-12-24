/* Sintetizador: de los registros del YM2612 a ondas de un ciclo para Paula.
 * Tres voces FM suenan directas en Paula (el tono es el periodo) y las demas se mezclan
 * por software en la cuarta. Cada onda es un ciclo exacto del sonido FM con las
 * envolventes de ese instante, y se recalcula cuando los moduladores cambian de nivel. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef signed char s8; typedef short s16; typedef int s32;
#include "sinttab.h"
s16 sint_sin[1024]; u16 sint_amp[1024];
void sint_tabs(void){
    for(u32 i=0;i<1024;i++){ s16 v=sint_s4[i&256?255-(i&255):i&255]; sint_sin[i]=i&512?-v:v; sint_amp[i]=i<900?(sint_a8[i&63]+(4u<<(i>>6)))>>(3+(i>>6)):0; } }
#define AUD(v) ((volatile u16*)(0xdff0a0+(v)*16))
#define DMACON (*(volatile u16*)0xdff096)
extern u8 ymr[6][256],ymkey[16],ymlfo,bigmem; extern u8*chiphi;
extern u32 opgen(s16*dst,const s16*mod,u32 n,u32 step,u32 amp,u32 add,u32 ph),opfb(s16*dst,s16*last,u32 n,u32 step,u32 amp,u32 sh,u32 ph);   /* fase de 16 bits; devuelven la final */
extern void mixv(s8*dst,const s8*w,u32 width,u32*phase,u32 inc,u32 n,u32 add);
#define MIXN 92
#define MIXP 325                                /* 325*92 = 5*5980: la mezcla va clavada al temporizador */
#define CLK 3579545u
#define WMAX 128
#define NMAX 256
struct op { u16 lev,ref; u8 st,ar,dr,sr,rr,tl,mul; u16 sl; };          /* lev: atenuacion en 1/64 de paso */
struct ch { struct op o[4]; u8 alg,fb,key,on,dirty,slot; s16 last[2]; u16 fn,blk; u32 freq;   /* freq: Hz*256 del ciclo */
    u8 lg,sh,vol,g2; u16 cref,score; u8 tog; s8*w; u32 ph; u8 mv; s8 mw[WMAX]; u8 pms,nz; u16 oph[4]; };
static struct ch cs[6]; static s8*chipw[6][2],*mixb[2],*sil; static u8 owner[3]={255,255,255};
u16 sndt; u8 half,mixi; static u16 pcmleft; u8 gain=2; static s32 lfo; static u16 lfoph;
static const u16 lfoinc[8]={2179,3044,3296,3488,3767,5272,26334,39528}; static const u8 pmd[8]={0,2,4,6,8,12,24,47};   /* profundidad: 1/2^20 por unidad de triangulo */
static const u8 carr[8]={8,8,8,8,10,14,14,15};
static s8 mixf[MIXN] __attribute__((aligned(4)));
static s16 b1[NMAX],b2[NMAX],bo[NMAX];

void synth_init(void){
    s8*p=(s8*)chiphi-12288;
    for(u32 i=0;i<3072;i++)((u32*)p)[i]=0;
    for(u32 c=0;c<6;c++)for(u32 k=0;k<2;k++){chipw[c][k]=p;p+=NMAX;}
    for(u32 k=0;k<2;k++){mixb[k]=p;p+=96;} sil=p;
    for(u32 c=0;c<6;c++){ cs[c].slot=255; cs[c].w=sil; cs[c].lg=5; for(u32 k=0;k<4;k++){cs[c].o[k].lev=1023*64;cs[c].o[k].st=3;} }
    DMACON=0x000f; *(volatile u16*)0xdff09e=0x00ff;
    for(u32 v=0;v<4;v++){ volatile u16*a=AUD(v); *(volatile u32*)a=(u32)(v==3?mixb[0]:sil); a[2]=v==3?MIXN/4:16; a[3]=v==3?MIXP:400; a[4]=v==3?64:0; }
    DMACON=0x820f; for(volatile u32 i=0;i<200;i++); AUD(3)[2]=MIXN/2; }

/* registros nuevos: orden de operadores 1,3,2,4 en el chip */
static void params(struct ch*c,u8*r){
    static const u8 of[4]={0,8,4,12};
    r[0xb0+3]=0;
    u32 f=(r[0xa4]&7)<<8|r[0xa0],b=r[0xa4]>>3&7; c->fn=f;c->blk=b;
    c->alg=r[0xb0]&7; c->fb=r[0xb0]>>3&7; c->pms=r[0xb4]&7;
    u32 kc=b<<2|(f>>10&1)<<1|(((f>>10&1)&((f>>9|f>>8|f>>7)&1))|((~f>>10&1)&(f>>9&f>>8&f>>7&1)));
    for(u32 k=0;k<4;k++){ struct op*o=&c->o[k]; u8*q=r+of[k]; u32 ks=kc>>(3-(q[0x50]>>6));
        #define RT(x) ({ u32 z=(x); z?(z*2+ks>63?63:z*2+ks):0; })
        o->mul=q[0x30]&15; o->tl=q[0x40]&127; o->ar=RT(q[0x50]&31); o->dr=RT(q[0x60]&31); o->sr=RT(q[0x70]&31);
        o->rr=RT((q[0x80]&15)*2+1); u32 s=q[0x80]>>4; o->sl=(s==15?31:s)*32; } }
static u32 E4;                                   /* 4 en la maquina sin fast: pasos el doble de largos (velocidad +4 = x2) */
#define RR(r) ({ u32 r_=(r); r_=r_?r_+E4:0; r_>63?63:r_; })
static void env(struct op*o,u32 key){
    u32 l=o->lev;
    if(!key){ o->st=3; l+=sint_dec[RR(o->rr)]; }
    else if(o->st==0){ l=l*sint_att[RR(o->ar)]>>16; if(l<4*64){l=0;o->st=1;} }
    else if(o->st==1){ l+=sint_dec[RR(o->dr)]; if(l>=(u32)o->sl<<6){ if(!(o->st=2,0)&&l>((u32)o->sl<<6)+2048)l=(u32)o->sl<<6; } }
    else l+=sint_dec[RR(o->sr)];
    o->lev=l>1023*64?1023*64:l; }
#define ATT(o) ({ u32 a_=((o)->lev>>6)+((o)->tl<<3); a_>1023?1023:a_; })

static const u8 pdiv[16]={1,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30};
/* calcula la onda de un ciclo del canal */
static void wave(struct ch*c,u32 nmax){
    u32 A[4],m[4],ph[4]={0,0,0,0},g=0; u32 car=carr[c->alg];
    for(u32 k=0;k<4;k++){ struct op*o=&c->o[k]; u32 a=ATT(o); o->ref=a; A[k]=sint_amp[a]; if(A[k]<6&&!(car>>k&1))A[k]=0;
        m[k]=pdiv[o->mul]; if(A[k]>5){ u32 x=m[k],y=g; while(y){u32 t=x%y;x=y;y=t;} g=x; } }
    if(!g)g=2; for(u32 k=0;k<4;k++)m[k]=A[k]>5?m[k]/g:1;
    c->g2=g; u32 f=((u32)c->fn*g*6655u>>10)<<c->blk>>1,n,st[4];            /* Hz*256 del ciclo: fnum*2^blk*7670453/(144*2^21)*g/2 */
    /* realimentacion fuerte = ruido (platos, golpes): no hay ciclo que repetir, se genera seguido */
    c->nz=c->fb>4&&(u32)A[0]*2>>(10-c->fb)>700;
    if(c->nz){ n=bigmem?230:130; u32 q=bigmem?1219:2156; for(u32 k=0;k<4;k++){ u32 x=f*m[k]; if(x>3000000)x=3000000; st[k]=x*q>>16; ph[k]=c->oph[k]; } c->freq=~0u; c->lg=0; }
    else { c->freq=f; u32 lg=5; while((1u<<lg)<nmax&&(f<<(lg+1)>>8)<20000)lg++; while(lg>2&&(f<<lg>>8)>20000)lg--;
        n=1<<lg; c->lg=lg; for(u32 k=0;k<4;k++)st[k]=(65536>>lg)*m[k]; }
    #define G(d,mm,k,ad) ph[k]=opgen(d,mm,n,st[k],A[k],ad,ph[k])
    if(A[0]) ph[0]=opfb(b1,c->last,n,st[0],A[0],c->fb?10-c->fb:16,ph[0]); else for(u32 i=0;i<n;i++)b1[i]=0;
    const s16*m1=A[0]?b1:0;
    switch(c->alg){
    case 0: G(b2,m1,1,0); G(b2,b2,2,0); G(bo,b2,3,0); break;
    case 1: G(b1,0,1,1); G(b2,b1,2,0); G(bo,b2,3,0); break;
    case 2: G(b2,0,1,0); G(b1,b2,2,1); G(bo,b1,3,0); break;
    case 3: G(b2,m1,1,0); G(b2,0,2,1); G(bo,b2,3,0); break;
    case 4: G(bo,m1,1,0); G(b2,0,2,0); G(bo,b2,3,1); break;
    case 5: G(bo,m1,1,0); G(bo,m1,2,1); G(bo,m1,3,1); break;
    case 6: G(bo,m1,1,0); G(bo,0,2,1); G(bo,0,3,1); break;
    default: for(u32 i=0;i<n;i++)bo[i]=b1[i]; G(bo,0,1,1); G(bo,0,2,1); G(bo,0,3,1); }
    for(u32 k=0;k<4;k++)c->oph[k]=ph[k];
    u32 pk=0; for(u32 i=0;i<n;i++){ s32 v=bo[i]; if(v<0)v=~v; pk|=v; }
    u32 sh=0; while(pk>>sh>127)sh++; c->sh=sh;
    c->tog^=1; s8*w=chipw[c-cs][c->tog]; for(u32 i=0;i<n;i++)w[i]=bo[i]>>sh; c->w=w;
    u32 cr=1023; for(u32 k=0;k<4;k++)if(car>>k&1&&c->o[k].ref<cr)cr=c->o[k].ref; c->cref=cr; c->dirty=0; c->mv=255; }

/* volumen 0..64 con la envolvente actual de las portadoras; tambien mide cuanto ha envejecido la onda */
static void level(struct ch*c){
    u32 car=carr[c->alg],cr=1023,s=0; for(u32 k=0;k<4;k++){ u32 a=ATT(&c->o[k]);
        if(car>>k&1){ if(a<cr)cr=a; } else { u32 r=c->o[k].ref,d=a>r?a-r:r-a,lo=a<r?a:r; if(lo<560)s+=d; } }
    s32 d=(s32)cr-c->cref; c->score=c->nz?3000:s+(d<-64?-d:0);
    u32 v=0; if(cr<700){ u32 full=(u32)gain*((8192u>>(13-(c->sh>6?6:c->sh)-0))); /* 64*2^sh/64 */
        u32 a=d>=0?sint_amp[d>1023?1023:d]:8191; v=(full*a>>13); if(!v&&cr<560)v=1; if(v>64)v=64; }
    c->vol=v; }

static u32 per(struct ch*c){
    if(c->nz)return bigmem?260:460;
    u32 f=c->freq<<c->lg; if(!f)return 65535; u32 p=(CLK<<8)/f; if(c->pms)p-=(s32)p*pmd[c->pms]*lfo>>17; return p; }

void synth(void){
    sndt++;
    /* mezcla: el bufer preparado en el paso anterior sale ahora */
    *(volatile u32*)AUD(3)=(u32)mixb[mixi]; mixi^=1;
    if(pcmleft){ if(!--pcmleft){ AUD(0)[4]=AUD(1)[4]=0; } else if(pcmleft&&AUD(0)[4]){ for(u32 v=0;v<2;v++){ *(volatile u32*)AUD(v)=(u32)sil; AUD(v)[2]=16; } } }
    if(ymlfo&8){ lfoph+=lfoinc[ymlfo&7]; s32 t=(s16)lfoph>>8; lfo=(t<0?~t:t)*2-127; } else lfo=0;
    u32 st=bigmem?2:4,nmax=bigmem?128:32; half=(half+1)&(st-1); E4=bigmem?0:4;
    struct ch*worst=0;
    for(u32 i=0;i<6;i++){ if((i&(st-1))!=half&&!ymkey[8+i])continue;
        struct ch*c=&cs[i]; u8*r=ymr[i]; u32 k=ymkey[i];
        if(r[0xa3]|r[0xa7]|r[0xb3]|r[0xb7]|r[0x43]|r[0x47]|r[0x4b]|r[0x4f]|r[0x8f]){
            u32 tone=r[0xb3]|r[0x8f]; u16 of=c->fn,ob=c->blk; r[0xb7]=r[0xa3]=r[0xa7]=r[0xb3]=r[0x43]=r[0x47]=r[0x4b]=r[0x4f]=r[0x8f]=0; params(c,r);
            if(tone)c->dirty=1; if((of!=c->fn||ob!=c->blk)&&c->g2){ if(!c->nz)c->freq=((u32)c->fn*c->g2*6655u>>10)<<c->blk>>1; if(ob!=c->blk)c->dirty=1; } }
        if(ymkey[8+i]){ ymkey[8+i]=0; if(k){ for(u32 j=0;j<4;j++)if(k>>j&1){ c->o[j].st=0; if(c->o[j].ar>=60){c->o[j].lev=0;c->o[j].st=1;} } c->on=1; c->dirty=2; c->last[0]=c->last[1]=0; } }
        if(!c->on)continue;
        for(u32 j=0;j<4;j++)env(&c->o[j],k>>j&1);
        if(c->dirty==2||c->nz)wave(c,nmax);
        level(c);
        if(!c->vol&&!k){ c->on=0; if(c->slot<3){owner[c->slot]=255;c->slot=255;} continue; }
        if(c->dirty)c->score=2000;
        if(c->score>48&&!c->nz&&(!worst||c->score>worst->score))worst=c; }
    if(worst&&(!bigmem||(sndt&1)||worst->score>=2000)){ wave(worst,nmax); level(worst); }
    /* reparto: las mas agudas directas, el resto a la mezcla */
    for(u32 i=0;i<6;i++){ struct ch*c=&cs[i]; if(!c->on||c->slot<3)continue;
        u32 b=255; for(u32 v=pcmleft?2:0;v<3;v++)if(owner[v]==255){b=v;break;}
        if(b==255){ u32 lo=c->freq/2; for(u32 v=pcmleft?2:0;v<3;v++){ struct ch*o=&cs[owner[v]]; if(!o->nz&&o->freq<lo){lo=o->freq;b=v;} } if(b!=255){ cs[owner[b]].slot=255; } }
        if(b!=255){ owner[b]=i; c->slot=b; } }
    for(u32 v=pcmleft?2:0;v<3;v++){ volatile u16*a=AUD(v); if(owner[v]==255){a[4]=0;continue;}
        struct ch*c=&cs[owner[v]]; u32 p=per(c); if(p<124)p=124; if(p>65535)p=65535;
        *(volatile u32*)a=(u32)c->w; a[2]=c->nz?(bigmem?115:65):1<<(c->lg-1); a[3]=p; a[4]=c->vol; }
    /* mezcla por software: hasta tres voces, normalizadas para que no desborden */
    struct ch*mx[6]; u32 nm=0,sum=0;
    for(u32 i=0;i<6;i++){ struct ch*c=&cs[i]; if(c->on&&c->slot==255&&c->vol&&!c->nz){ mx[nm++]=c; } }
    while(nm>(bigmem?3u:2u)){ u32 q=0; for(u32 i=1;i<nm;i++)if(mx[i]->vol<mx[q]->vol)q=i; mx[q]=mx[--nm]; }
    for(u32 i=0;i<nm;i++)sum+=mx[i]->vol;
    s8*d=bigmem?mixf:mixb[mixi];                 /* byte a byte en fast; a chip se copia de 4 en 4 */
    if(!nm){ for(u32 i=0;i<MIXN/4;i++)((u32*)d)[i]=0; }
    for(u32 i=0;i<nm;i++){ struct ch*c=mx[i]; u32 v=sum>64?c->vol*64/sum:c->vol,n=1<<c->lg;
        if(c->mv!=v){ c->mv=v; for(u32 j=0;j<n;j++)c->mw[j]=c->w[j]*(s32)v>>6; }
        mixv(d,c->mw,c->lg,&c->ph,(c->pms?c->freq+((s32)(c->freq>>4)*pmd[c->pms]*lfo>>13):c->freq)*1523u,MIXN,i); }     /* 2^32/(256*11014) */
    if(bigmem){ u32*o=(u32*)mixb[mixi]; const u32*q=(const u32*)mixf; for(u32 i=0;i<MIXN/4;i++)*o++=*q++; }
}
/* voz digital: 8 bits a 8,5 kHz por los dos lados */
void pcm_stop(void){ if(pcmleft){ AUD(0)[4]=AUD(1)[4]=0; pcmleft=1; } }
void pcm_play(u32 from,u32 n,u32 vol){
    if(vol<3||n<4)return;
    from&=0xfffff;                              /* la copia de chip */
    for(u32 v=0;v<2;v++)if(owner[v]!=255){cs[owner[v]].slot=255;owner[v]=255;}
    DMACON=3; for(u32 i=0;i<3;i++){ u8 y=*(volatile u8*)0xdff006; while(*(volatile u8*)0xdff006==y); }
    for(u32 v=0;v<2;v++){ volatile u16*a=AUD(v); *(volatile u32*)a=(from+1)&~1; a[2]=n>>1; a[3]=421; a[4]=vol<10?32:64; }
    DMACON=0x8203; for(u32 i=0;i<3;i++){ u8 y=*(volatile u8*)0xdff006; while(*(volatile u8*)0xdff006==y); }
    pcmleft=n*120/8500+2; }
