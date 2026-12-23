| ================================================= sonido: YM2612 -> Paula
| El driver Z80 del juego, traducido a 68000 (zdrv.s), escribe registros FM en ymr;
| sint.c los convierte en ondas de un ciclo para los cuatro canales de Paula.
	.equ CUSTOM,0xdff000
	.equ CIAB,0xbfd000
	.equ NPCM,12
	.equ PCMTAB,rom0+0xEBD74
	.text
	.globl	sound_init,x_level6,ymr,ymkey,ymlfo
| registro global: d0 registro, d4 dato
L_8:	cmpi.b	#0x28,%d0
	jbne	1f
	moveq	#7,%d5			| 0x28: bits 4-7 operadores, 0-2 canal
	and.w	%d4,%d5
	cmpi.w	#4,%d5
	jbcs	2f
	subq.w	#1,%d5
2:	move.l	%a0,-(%sp)
	lea	ymkey,%a0
	move.b	%d4,%d7
	lsr.b	#4,%d7
	jbeq	3f
	st	8(%a0,%d5.w)		| ataque pendiente
3:	move.b	%d7,(%a0,%d5.w)
	movea.l	(%sp)+,%a0
	jbra	9f
1:	cmpi.b	#0x22,%d0
	jbne	9f
	move.b	%d4,ymlfo
9:	exg	%d0,%d4
	rts
| registro de canal: d0 registro base (30..B4), d4 dato, canal en 1D05
L_18:	movem.l	%d1/%a0,-(%sp)
	moveq	#7,%d1
	and.b	0x1d05(%a6),%d1
	lsl.w	#8,%d1
	move.b	%d0,%d1
	lea	ymr,%a0
	move.b	%d4,(%a0,%d1.w)
	st	3(%a0,%d1.w)		| cambiado
	movem.l	(%sp)+,%d1/%a0
	exg	%d0,%d4
	rts
L_1f9:	rts				| PSG: el driver solo lo silencia
L_1e40:	move.b	%d0,0x1e31(%a6)		| banco de 32K
	moveq	#0,%d7
	move.b	%d0,%d7
	swap	%d7
	lsr.l	#1,%d7
	subi.l	#0x8000,%d7
	addi.l	#rom0,%d7
	movea.l	%d7,%a4
	rts
L_550:	move.w	%d3,%d2			| HL = H*L
	andi.w	#0xff,%d2
	lsr.w	#8,%d3
	mulu.w	%d2,%d3
	rts
L_538:	moveq	#0,%d7			| HL/E -> L cociente, H resto
	move.b	%d2,%d7
	jbeq	1f
	andi.l	#0xffff,%d3
	divu.w	%d7,%d3
	move.b	%d3,%d7
	swap	%d3
	lsl.w	#8,%d3
	move.b	%d7,%d3
	move.b	%d2,%d0
	rts
1:	lsl.w	#8,%d3
	move.b	#0xff,%d3
	rts

sound_init:
	jbsr	synth_init
	move.b	#0x7f,CIAB+0xd00	| solo temporizador A
	tst.b	CIAB+0xd00
	move.b	#5979&255,CIAB+0x400	| 119,7 Hz: justo 92 muestras de la mezcla
	move.b	#5979>>8,CIAB+0x500
	move.b	#0x81,CIAB+0xd00
	move.b	#0x11,CIAB+0xe00
	rts

| ------------------------------------------------ interrupcion a 120 Hz
x_level6:
	tst.b	CIAB+0xd00
	move.w	#0x2000,CUSTOM+0x9c
	tst.b	sndbusy
	jbne	9f
	tst.b	sndinit
	jbeq	9f
	st	sndbusy
	btst	#0,(%sp)			| interrumpio al nivel 3 (o superior)? entonces no se le deja reentrar
	jbne	1f
	move.w	#0x2200,%sr		| deja pasar al blitter y al barrido
	jbra	2f
1:	move.w	#0x2300,%sr
2:	movem.l	%d0-%d7/%a0-%a6,-(%sp)
	jbsr	snd120
	jbsr	synth
	movem.l	(%sp)+,%d0-%d7/%a0-%a6
	clr.b	sndbusy
9:	rte

snd120:	lea	zram,%a6
	move.b	0x1e30(%a6),%d0
	jbeq	4f
	clr.b	0x1e30(%a6)
	cmpi.b	#2,%d0
	jbne	3f
	tst.b	0x1e32(%a6)
	jbne	4f
	move.b	#1,0x1e32(%a6)
	jbsr	L_1e3			| al entrar en modo PCM el original apaga el FM
	jbra	4f
3:	tst.b	0x1e32(%a6)
	jbeq	4f
	clr.b	0x1e32(%a6)
	jbsr	pcm_stop
4:	tst.b	0x1e32(%a6)
	jbne	5f
	jbsr	L_300
	jbra	L_55f
5:	lea	0x1e00(%a6),%a0
	jbsr	pcm_req
	lea	0x1e08(%a6),%a0
pcm_req:
	tst.b	(%a0)
	jbeq	9f
	clr.b	(%a0)
	move.b	4(%a0),%d0
	or.b	5(%a0),%d0
	jbeq	pcm_stop
	moveq	#0,%d0			| direccion: banco, alto, bajo
	move.b	1(%a0),%d0
	swap	%d0
	lsr.l	#1,%d0
	moveq	#0,%d1
	move.b	2(%a0),%d1
	andi.w	#0x7f,%d1
	lsl.w	#8,%d1
	move.b	3(%a0),%d1
	add.l	%d1,%d0
	moveq	#0,%d1
	move.b	4(%a0),%d1
	lsl.w	#8,%d1
	move.b	5(%a0),%d1
	moveq	#15,%d2
	and.b	6(%a0),%d2
	move.l	%d2,-(%sp)
	move.l	%d1,-(%sp)
	move.l	%d0,-(%sp)
	jbsr	pcm_play		| (desde, bytes, volumen)
	lea	12(%sp),%sp
9:	rts
| ------------------------------------------------ nucleos del sintetizador
	.globl	opgen,opfb,mixv
| opgen(dst, mod|0, n, paso, amp, sumar, fase): seno modulado en fase
opgen:	movem.l	%d2-%d7/%a2-%a3,-(%sp)
	movea.l	36(%sp),%a0
	movea.l	40(%sp),%a1
	move.l	44(%sp),%d7
	move.l	48(%sp),%d6
	move.l	52(%sp),%d5
	lea	sint_sin,%a2
	move.l	60(%sp),%d0		| fase: 65536 por ciclo
	move.w	#1023,%d4
	moveq	#15,%d3
	subq.w	#1,%d7
	tst.l	56(%sp)
	jbne	5f
	move.l	%a1,%d1
	jbeq	3f
1:	move.w	(%a1)+,%d1
	asr.w	#1,%d1
	move.w	%d0,%d2
	lsr.w	#6,%d2
	add.w	%d2,%d1
	and.w	%d4,%d1
	move.w	(%a2,%d1.w*2),%d1
	muls.w	%d5,%d1
	asr.l	%d3,%d1
	add.w	%d6,%d0
	move.w	%d1,(%a0)+
	dbra	%d7,1b
	jbra	9f
3:	move.w	%d0,%d1
	lsr.w	#6,%d1
	move.w	(%a2,%d1.w*2),%d1
	muls.w	%d5,%d1
	asr.l	%d3,%d1
	add.w	%d6,%d0
	move.w	%d1,(%a0)+
	dbra	%d7,3b
	jbra	9f
5:	cmpi.w	#6,%d5
	jbcs	9f
	move.l	%a1,%d1
	jbeq	7f
6:	move.w	(%a1)+,%d1
	asr.w	#1,%d1
	move.w	%d0,%d2
	lsr.w	#6,%d2
	add.w	%d2,%d1
	and.w	%d4,%d1
	move.w	(%a2,%d1.w*2),%d1
	muls.w	%d5,%d1
	asr.l	%d3,%d1
	add.w	%d6,%d0
	add.w	%d1,(%a0)+
	dbra	%d7,6b
	jbra	9f
7:	move.w	%d0,%d1
	lsr.w	#6,%d1
	move.w	(%a2,%d1.w*2),%d1
	muls.w	%d5,%d1
	asr.l	%d3,%d1
	add.w	%d6,%d0
	add.w	%d1,(%a0)+
	dbra	%d7,7b
9:	movem.l	(%sp)+,%d2-%d7/%a2-%a3
	rts
| opfb(dst, ultimas[2], n, paso, amp, desplazamiento, fase): operador 1 con realimentacion
opfb:	movem.l	%d2-%d7/%a2-%a3,-(%sp)
	movea.l	36(%sp),%a0
	movea.l	40(%sp),%a1
	move.l	44(%sp),%d7
	move.l	48(%sp),%d6
	move.l	52(%sp),%d5
	move.l	56(%sp),%d4
	lea	sint_sin,%a2
	move.l	60(%sp),%d0
	movem.w	(%a1),%d2-%d3
	subq.w	#1,%d7
1:	move.l	%d2,%d1
	add.l	%d3,%d1
	asr.l	%d4,%d1
	move.w	%d0,%a3
	exg	%d0,%a3
	lsr.w	#6,%d0
	add.w	%d0,%d1
	move.w	%a3,%d0
	andi.w	#1023,%d1
	move.w	(%a2,%d1.w*2),%d1
	muls.w	%d5,%d1
	add.l	%d1,%d1
	swap	%d1
	ext.l	%d1
	add.w	%d6,%d0
	move.l	%d3,%d2
	move.l	%d1,%d3
	move.w	%d1,(%a0)+
	dbra	%d7,1b
	movem.w	%d2-%d3,(%a1)
	movem.l	(%sp)+,%d2-%d7/%a2-%a3
	rts
| mixv(dst, onda, log2, fase*, inc, n, sumar)
mixv:	movem.l	%d2-%d6/%a2,-(%sp)
	movea.l	28(%sp),%a0
	movea.l	32(%sp),%a1
	move.l	36(%sp),%d4
	movea.l	40(%sp),%a2
	move.l	(%a2),%d0
	move.l	44(%sp),%d1
	move.l	48(%sp),%d5
	lsr.w	#2,%d5
	subq.w	#1,%d5
	tst.l	52(%sp)
	jbne	2f
1:	.rept	4
	add.l	%d1,%d0
	bfextu	%d0{#0:%d4},%d2
	move.b	(%a1,%d2.w),(%a0)+
	.endr
	dbra	%d5,1b
	jbra	3f
2:	.rept	4
	add.l	%d1,%d0
	bfextu	%d0{#0:%d4},%d2
	move.b	(%a1,%d2.w),%d3
	add.b	%d3,(%a0)+
	.endr
	dbra	%d5,2b
3:	move.l	%d0,(%a2)
	movem.l	(%sp)+,%d2-%d6/%a2
	rts
	.include "zdrv.s"
	.bss
	.globl	sndbusy
	.balign	4
ymr:	.ds.b	6*256
ymkey:	.ds.b	16
ymlfo:	.ds.b	1
sndbusy: .ds.b	1
	.text
