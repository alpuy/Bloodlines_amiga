| ============================================================
|  Capa de hardware: VDP simulado, interrupciones, entradas del parcheador
|  Mapa del bloque (se mueve entero si hay memoria fast):
|   000000 programa  100000 RAM del juego  110000 VRAM  120000 RAM Z80  122000 motor
| ============================================================
	.equ CUSTOM,0xdff000
	.text
	.globl _start
| entrada: d0 = CPU (2,3,4,6)  a0,a1 = chip libre [desde,hasta)  d1: bit 0 = bloque en fast con 512 KB libres tras _end, bit 1 = 50 Hz, bit 2 = mitad de imagenes
_start:
	move.w	#0x2700,%sr
	lea	gram+0xff00,%sp
	lea	__bss_start,%a2
	lea	_end,%a3
1:	clr.l	(%a2)+
	cmpa.l	%a3,%a2
	jbcs	1b
	move.l	%a0,chiplo
	move.l	%a1,chiphi
	move.b	%d0,cputype
	bclr	#1,%d1
	sne	pal50
	bclr	#2,%d1
	sne	medop
	move.b	%d1,bigmem
	lea	gram,%a2
	move.w	#0x7fff,%d0
2:	clr.l	(%a2)+			| RAM del juego + VRAM
	dbra	%d0,2b
	lea	zram,%a2
	move.w	#0x7ff,%d0
3:	clr.l	(%a2)+
	dbra	%d0,3b
	lea	CUSTOM,%a5
	move.w	#0x7fff,0x9a(%a5)
	move.w	#0x7fff,0x9c(%a5)
	move.w	#0x7fff,0x96(%a5)
	tst.b	bigmem			| vectores tambien en fast
	jbeq	4f
	lea	rom0,%a0
	movec	%a0,%vbr
4:	jbsr	engine_init
	jbsr	sound_init
	move.b	#0x7f,0xbfed01		| CIAA: solo teclado
	tst.b	0xbfed01
	move.b	#0x88,0xbfed01
	move.b	#0,0xbfee01
	move.w	#0x7fff,CUSTOM+0x9c
	move.w	#0x83c0,CUSTOM+0x96	| DMAEN BPL COP BLT  (SPR no)
	move.w	#0xe068,CUSTOM+0x9a	| INTEN EXTER BLIT VERTB PORTS
	jsr	rom0+0xa98
	jsr	rom0+0xb50
	jmp	rom0+0x360
	.skip	6

| ------------------------------------------------ puerto de control del VDP
| d0.w valor. Conserva todo.
	.globl	ctrl_w,data_w
ctrl_w:
	tst.b	pend
	jbeq	0f
	cmpi.w	#0x4000,%d0		| segunda palabra: siempre pequena; si no, resincroniza
	jbcs	ctrl2
	clr.b	pend
0:
	movem.l	%d0-%d1,-(%sp)
	move.w	%d0,%d1
	andi.w	#0xC000,%d1
	cmpi.w	#0x8000,%d1
	jbeq	ctrlreg
	move.w	%d0,cmdhi
	st	pend
	movem.l	(%sp)+,%d0-%d1
	rts
ctrl2:	movem.l	%d0-%d2,-(%sp)
	clr.b	pend
	move.w	cmdhi,%d1
	move.w	%d1,%d2
	andi.w	#0x3fff,%d1
	ror.w	#2,%d0
	andi.w	#0xC000,%d0
	or.w	%d0,%d1
	move.w	%d1,vaddr
	rol.w	#2,%d2
	andi.w	#3,%d2
	move.w	2(%sp),%d0		| CD2..
	lsr.w	#2,%d0
	andi.w	#4,%d0
	or.w	%d0,%d2
	move.w	%d2,vcode
	movem.l	(%sp)+,%d0-%d2
	rts
ctrlreg:
	move.w	%d0,%d1
	lsr.w	#8,%d1
	andi.w	#0x1f,%d1
	andi.w	#0xff,%d0
	tst.b	inhint
	jbne	1f
2:	move.w	%d0,(regs,%d1.w*2)
	movem.l	(%sp)+,%d0-%d1
	rts
1:	cmpi.w	#10,%d1
	jbeq	2b
	cmpi.w	#15,%d1
	jbeq	2b
	move.l	%a0,-(%sp)		| dentro del HBlank: apunta el cambio
	movea.l	evp,%a0
	move.w	curline,(%a0)+
	addi.w	#0x80,%d1
	move.w	%d1,(%a0)+
	move.w	%d0,(%a0)+
	move.l	%a0,evp
	movea.l	(%sp)+,%a0
	movem.l	(%sp)+,%d0-%d1
	rts
ctrl_l:	swap	%d0
	jbsr	ctrl_w
	swap	%d0
	jbra	ctrl_w

| ------------------------------------------------ puerto de datos
data_l:	swap	%d0
	jbsr	data_w
	swap	%d0
data_w:	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	moveq	#0,%d1
	move.w	vaddr,%d1
	cmpi.w	#1,vcode
	jbne	1f
	andi.l	#0xffff,%d0
	move.l	%d0,-(%sp)
	move.l	%d1,-(%sp)
	jbsr	vram_word
	addq.l	#8,%sp
	jbra	9f
1:	cmpi.w	#3,vcode
	jbne	2f
	andi.w	#0x7e,%d1
	tst.b	inhint
	jbne	5f
	move.w	%d0,(cram,%d1.w)
	st	paldirty
	jbra	9f
5:	movea.l	evp,%a0			| color durante el HBlank
	move.w	curline,(%a0)+
	lsr.w	#1,%d1
	move.w	%d1,(%a0)+
	move.w	%d0,(%a0)+
	move.l	%a0,evp
	jbra	9f
2:	cmpi.w	#5,vcode
	jbne	9f
	andi.w	#0x7e,%d1
	tst.b	inhint
	jbne	6f
	move.w	%d0,(vsram,%d1.w)
	jbra	9f
6:	cmpi.w	#4,%d1
	jbcc	9f
	movea.l	evp,%a0
	move.w	curline,(%a0)+
	lsr.w	#1,%d1
	addi.w	#0x40,%d1
	move.w	%d1,(%a0)+
	move.w	%d0,(%a0)+
	move.l	%a0,evp
9:	move.w	regs+15*2,%d1
	add.w	%d1,vaddr
	movem.l	(%sp)+,%d0-%d1/%a0-%a1
	rts

| ------------------------------------------------ DMA
| x_dma: d4 origen, d5 destino, d6 palabras, d7 autoincremento
	.globl	x_dma,x_dma2,x_satdma,x_sat2dma,x_fill,x_cramclr,x_paldma,x_vword,x_tilemap
x_dma:	movem.l	%d0-%d2/%a0-%a1,-(%sp)
	moveq	#0,%d1
	move.w	%d5,%d1
	andi.w	#0x3fff,%d1
	move.w	%d5,%d0
	andi.w	#0xC000,%d0
	or.w	%d0,%d1
	move.w	#2,regs+15*2
	moveq	#0,%d0
	move.b	%d7,%d0
	moveq	#0,%d2
	move.w	%d6,%d2
	move.l	%d0,-(%sp)
	move.l	%d2,-(%sp)
	move.l	%d1,-(%sp)
	move.l	%d4,-(%sp)
	jbsr	vram_dma		| (origen, destino, palabras, incremento)
	lea	16(%sp),%sp
	movem.l	(%sp)+,%d0-%d2/%a0-%a1
	rts
| variante: d0 bytes, d1 destino, d3 origen
x_dma2:	movem.l	%d0-%d2/%a0-%a1,-(%sp)
	move.w	#2,regs+15*2
	lsr.l	#1,%d0
	andi.l	#0xffff,%d0
	andi.l	#0xffff,%d1
	pea	2
	move.l	%d0,-(%sp)
	move.l	%d1,-(%sp)
	move.l	%d3,-(%sp)
	jbsr	vram_dma
	lea	16(%sp),%sp
	movem.l	(%sp)+,%d0-%d2/%a0-%a1
	rts
x_satdma:
	movem.l	%d0/%a0-%a1,-(%sp)
	lea	gram+0xEEB0,%a0
	lea	vram+0xA800,%a1
	moveq	#39,%d0
1:	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	dbra	%d0,1b
	movem.l	(%sp)+,%d0/%a0-%a1
	jmp	rom0+0x32686
x_sat2dma:
	movem.l	%d0/%a0-%a1,-(%sp)
	lea	gram+0xAC00,%a0
	lea	vram+0x9C00,%a1
	moveq	#39,%d0
1:	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	dbra	%d0,1b
	movem.l	(%sp)+,%d0/%a0-%a1
	rts
| relleno a cero: d5 orden de control (direccion), d7 longitud-1
x_fill:	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	move.l	%d5,%d0
	swap	%d0
	andi.l	#0x3fff,%d0
	move.w	%d5,%d1
	ror.w	#2,%d1
	andi.w	#0xC000,%d1
	or.w	%d1,%d0
	moveq	#0,%d1
	move.w	%d7,%d1
	addq.l	#1,%d1
	move.l	%d1,-(%sp)
	move.l	%d0,-(%sp)
	jbsr	vram_zero
	addq.l	#8,%sp
	movem.l	(%sp)+,%d0-%d1/%a0-%a1
	moveq	#0,%d6
	rts
x_cramclr:
	movem.l	%d0/%a0,-(%sp)
	lea	cram,%a0
	moveq	#31,%d0
1:	clr.l	(%a0)+
	dbra	%d0,1b
	st	paldirty
	movem.l	(%sp)+,%d0/%a0
	move.w	#2,regs+15*2
	rts
x_paldma:
	movem.l	%d0/%a0-%a1,-(%sp)
	lea	gram+0xF880,%a0
	lea	cram,%a1
	moveq	#31,%d0
1:	cmpm.l	(%a0)+,(%a1)+		| el juego la manda en cada cuadro: solo cuenta si cambia
	dbne	%d0,1b
	jbeq	3f
	st	paldirty
	subq.l	#4,%a0
	subq.l	#4,%a1
2:	move.l	(%a0)+,(%a1)+
	dbra	%d0,2b
3:	move.w	#2,regs+15*2
	movem.l	(%sp)+,%d0/%a0-%a1
	rts
| palabra d7 en VRAM d6
x_vword:
	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	moveq	#0,%d0
	move.w	%d7,%d0
	moveq	#0,%d1
	move.w	%d6,%d1
	move.l	%d0,-(%sp)
	move.l	%d1,-(%sp)
	jbsr	vram_word
	addq.l	#8,%sp
	movem.l	(%sp)+,%d0-%d1/%a0-%a1
	rts
| mapa de tiles: d5 orden, d6 filas-1, d7 columnas-1, a6 datos
x_tilemap:
1:	move.l	%d5,%d0
	jbsr	ctrl_l
	move.w	%d7,%d2
2:	move.w	(%a6)+,%d0
	jbsr	data_w
	dbra	%d2,2b
	addi.l	#0x800000,%d5
	dbra	%d6,1b
	rts

| ------------------------------------------------ envoltorios llamados con jsr
	.globl	x_ctrl_d0,x_ctrl_d1,x_ctrl_a0p,x_ctrll_d5,x_ctrll_d6,x_data_d0,x_data_d1,x_data_d2,x_data_d3,x_data_d6
x_ctrl_d0:
	jbra	ctrl_w
x_ctrl_d1:
	exg	%d0,%d1
	jbsr	ctrl_w
	exg	%d0,%d1
	rts
x_ctrl_a0p:
	move.l	%d0,-(%sp)
	move.w	(%a0)+,%d0
	jbsr	ctrl_w
	move.l	(%sp)+,%d0
	rts
x_ctrll_d5:
	exg	%d0,%d5
	jbsr	ctrl_l
	exg	%d0,%d5
	rts
x_ctrll_d6:
	exg	%d0,%d6
	jbsr	ctrl_l
	exg	%d0,%d6
	rts
x_data_d0:
	jbra	data_w
	.irp	r,1,2,3,6
x_data_d\r:
	exg	%d0,%d\r
	jbsr	data_w
	exg	%d0,%d\r
	rts
	.endr

| ------------------------------------------------ TRAPs: ocupan solo el codigo de
| operacion y leen los operandos originales, asi el codigo automodificable sigue valiendo
	.globl	x_trap1,x_trap2,x_trap3,x_trap4,x_trap5,x_trap6,x_trap7,x_trap8,x_linea,x_spur
	.macro	TENTER
	movem.l	%d0/%a0,-(%sp)
	movea.l	10(%sp),%a0
	.endm
	.macro	TEXIT
	movem.l	(%sp)+,%d0/%a0
	rte
	.endm
x_trap1:				| move.w #imm,VDP
	TENTER
	move.w	(%a0),%d0
	addq.l	#6,10(%sp)
	btst	#2,5(%a0)
	jbne	1f
	jbsr	data_w
	TEXIT
1:	jbsr	ctrl_w
	TEXIT
x_trap2:				| move.l #imm,VDP
	TENTER
	move.l	(%a0),%d0
	addq.l	#8,10(%sp)
	btst	#2,7(%a0)
	jbne	1f
	jbsr	data_l
	TEXIT
1:	jbsr	ctrl_l
	TEXIT
x_trap3:				| move.w abs,abs
	TENTER
	addq.l	#8,10(%sp)
	cmpi.w	#0x00C0,(%a0)
	jbeq	3f
	btst	#2,7(%a0)
	jbne	1f
	movea.l	(%a0),%a0
	move.w	(%a0),%d0
	jbsr	data_w
	TEXIT
1:	movea.l	(%a0),%a0
	move.w	(%a0),%d0
	jbsr	ctrl_w
	TEXIT
3:	movea.l	4(%a0),%a0		| contador HV
	move.w	curline,%d0
	lsl.w	#8,%d0
	move.w	%d0,(%a0)
	TEXIT
x_trap4:				| cmpi.b #imm,HV
	TENTER
	addq.l	#6,10(%sp)
	move.b	curline+1,%d0
	cmp.b	1(%a0),%d0
	move.w	%sr,%d0
	andi.w	#0x1f,%d0
	andi.b	#0xE0,9(%sp)
	or.b	%d0,9(%sp)
	TEXIT
x_trap5:				| move.w #imm,(a0) control
	TENTER
	move.w	(%a0),%d0
	addq.l	#2,10(%sp)
	jbsr	ctrl_w
	TEXIT
x_trap6:				| move.l #imm,(a0) control
	TENTER
	move.l	(%a0),%d0
	addq.l	#4,10(%sp)
	jbsr	ctrl_l
	TEXIT
x_trap7:				| move.l abs,-4(a0) datos
	TENTER
	addq.l	#6,10(%sp)
	movea.l	(%a0),%a0
	move.l	(%a0),%d0
	jbsr	data_l
	TEXIT
x_trap8:				| move.w d0,(a0) control
	jbsr	ctrl_w
	rte
x_linea:				| codigos A00x: accesos indirectos por (a5)
	move.l	%a1,-(%sp)
	movea.l	6(%sp),%a1
	cmpi.b	#5,1(%a1)
	jbcs	9f
	cmpi.b	#7,1(%a1)
	jbcc	x_jmpi
	cmpi.b	#5,1(%a1)
	jbne	8f
	movea.w	(%a0)+,%a4		| A005: movea.w (a0)+,a4
	adda.l	#gram+0x10000,%a4
	jbra	7f
8:	movea.w	(%a0)+,%a5		| A006: movea.w (a0)+,a5
	adda.l	#gram+0x10000,%a5
7:	movea.l	(%sp)+,%a1
	addq.l	#2,2(%sp)
	rte
9:	movea.l	(%sp)+,%a1
	TENTER
	move.w	(%a0)+,%d0
	andi.w	#15,%d0
	subq.w	#1,%d0
	jbne	1f
	addq.l	#4,10(%sp)		| move.l d5,4(a5)
	move.l	%d5,%d0
	jbsr	ctrl_l
	TEXIT
1:	subq.w	#1,%d0
	jbne	2f
	addq.l	#2,10(%sp)		| move.w d4,(a5)
	move.w	%d4,%d0
	jbsr	data_w
	TEXIT
2:	subq.w	#1,%d0
	jbne	3f
	addq.l	#8,10(%sp)		| move.l #imm,4(a5)
	move.l	(%a0),%d0
	jbsr	ctrl_l
	TEXIT
3:	addq.l	#4,10(%sp)		| move.w #imm,(a5)
	move.w	(%a0),%d0
	jbsr	data_w
	TEXIT
| saltos por puntero de tabla (jmp (a0), jmp (a1)): pasa a la copia rapida del programa
x_jmpi:	jbeq	2f
	cmpi.b	#8,1(%a1)
	jbeq	3f
2:	cmpa.l	#0x100000,%a0
	jbcc	4f
	adda.l	#rom0,%a0
4:	movea.l	(%sp)+,%a1
	move.l	%a0,2(%sp)
	rte
3:	movea.l	(%sp)+,%a1
	cmpa.l	#0x100000,%a1
	jbcc	5f
	adda.l	#rom0,%a1
5:	move.l	%a1,2(%sp)
	rte
x_spur:	rte
| excepcion inesperada: guarda contexto y pantalla roja
	.globl	x_crash
x_crash:
	movem.l	%d0-%d7/%a0-%a7,crashregs
	move.l	2(%sp),crashpc
	move.w	6(%sp),crashvec
	move.w	#0x2700,%sr
	move.w	#0x7fff,CUSTOM+0x9a
	move.w	#0x01a0,CUSTOM+0x96
1:	move.w	#0,CUSTOM+0x106
	move.w	#0xf00,CUSTOM+0x180
	jbra	1b

| ------------------------------------------------ bloques de los manejadores HBlank
	.globl	x_cram64,x_cram3384,x_vsall,x_vs20,x_vscopy
x_cram64:				| 64 colores desde a0 (B180)
	movem.l	%d0-%d1/%a1,-(%sp)
	moveq	#0,%d1
	moveq	#63,%d0
	jbra	cramn
x_cram3384:				| colores 2-15 y 32-39
	movem.l	%d0-%d1/%a1,-(%sp)
	moveq	#2,%d1
	moveq	#13,%d0
	pea	1f(%pc)
	movem.l	%d0-%d1/%a1,-(%sp)
	jbra	cramn
1:	moveq	#32,%d1
	moveq	#7,%d0
cramn:	movea.l	evp,%a1
2:	move.w	curline,(%a1)+
	move.w	%d1,(%a1)+
	move.w	(%a0)+,(%a1)+
	addq.w	#1,%d1
	dbra	%d0,2b
	move.l	%a1,evp
	movem.l	(%sp)+,%d0-%d1/%a1
	rts
x_vsall:				| todas las columnas = F530, plano B = -32
	move.l	gram+0xF530,%d0
	move.w	#-32,%d0
	move.l	%d0,vsram
	rts
x_vs20:	movem.l	%d0/%a0-%a1,-(%sp)
	lea	gram+0xF530,%a0
	lea	vsram,%a1
	moveq	#19,%d0
1:	move.l	(%a0)+,(%a1)+
	dbra	%d0,1b
	movem.l	(%sp)+,%d0/%a0-%a1
	rts
x_vscopy:				| 20 columnas desde a1 (F530)
	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	tst.b	inhint
	jbne	2f
	lea	vsram,%a0
	moveq	#19,%d0
1:	move.l	(%a1)+,(%a0)+
	dbra	%d0,1b
	jbra	3f
2:	movea.l	evp,%a0
	move.w	curline,(%a0)+
	move.w	#0x42,(%a0)+		| las 20 columnas: el motor las lee de F530
	clr.w	(%a0)+
	move.l	%a0,evp
3:	movem.l	(%sp)+,%d0-%d1/%a0-%a1
	rts

| ejecuta el manejador HBlank del juego en modo grabacion (desde C)
	.globl	run_hint
run_hint:
	movem.l	%d0-%d7/%a0-%a6,-(%sp)
	move.l	cmdhi,-(%sp)
	move.w	vcode,-(%sp)
	move.w	regs+15*2,-(%sp)
	move.b	pend,-(%sp)
	clr.b	pend
	st	inhint
	clr.w	-(%sp)			| formato 0
	pea	1f
	move.w	%sr,-(%sp)
	jmp	gram+0xAA00
1:	clr.b	inhint
	move.b	(%sp)+,pend
	move.w	(%sp)+,regs+15*2
	move.w	(%sp)+,vcode
	move.l	(%sp)+,cmdhi
	movem.l	(%sp)+,%d0-%d7/%a0-%a6
	rts
| vacia la cache de instrucciones (y de datos en 040/060)
	.globl	flush_code
flush_code:
	cmpi.b	#4,cputype
	jbcc	1f
	movec	%cacr,%d0
	ori.w	#8,%d0
	movec	%d0,%cacr
	rts
1:	.word	0xf4f8			| cpusha bc
	rts

| ------------------------------------------------ interrupciones
	.globl	x_level2,x_level3
| cola del blitter: nodos de 36 bytes  con,wm,c,b,a,d,modCB,modAD,size.w,tipo.w
| Cada acceso a los registros espera al bus de la chip: solo se escriben los que cambian (tipo, lo pone put()).
| bltgo: arranca el nodo a0 y avanza bq_rd   (usa a0,a1)
	.globl	bltgo,dqret
bltgo:	movea.w	34(%a0),%a1
	jmp	bgt(%pc,%a1.w*4)
bgt:	bra.w	20f			| 0: todo
	bra.w	21f			| 1: mismas mascaras y modulos
	bra.w	22f			| 2: como 0, con A fijo a unos
	bra.w	23f			| 3: primera restauracion (A->D)
	bra.w	24f			| 4: otra restauracion
	bra.w	25f			| 5: otra del mismo ancho
	bra.w	27f			| 6: salto a la lista de dibujos de una imagen
	bra.w	26f			| 7: barrera, hasta que se hayan mostrado n imagenes
	bra.w	28f			| 8-10: como 0-2, pero es el ultimo de la lista
	bra.w	28f
	bra.w	28f
27:	lea	36(%a0),%a1		| por donde seguira la cola
	cmpa.l	bq_lim,%a1
	jbne	31f
	movea.l	bq,%a1
31:	move.l	%a1,dqret
	movea.l	(%a0),%a0
	jbra	bltgo
26:	movea.w	shown,%a1
	suba.w	(%a0),%a1
	cmpa.w	#0,%a1
	jblt	32f
	lea	36(%a0),%a0
	cmpa.l	bq_lim,%a0
	jbne	33f
	movea.l	bq,%a0
33:	move.l	%a0,bq_rd
	jbsr	fchk			| la imagen podia no tener ninguna copia
	cmpa.l	bq_wr,%a0
	jbne	bltgo
	clr.b	blt_run
	rts
32:	st	bwait			| blt_run sigue puesto: el barrido lo reanuda
	rts
28:	movea.w	34(%a0),%a1
	jsr	bgt-32(%pc,%a1.w*4)
	move.l	dqret,bq_rd
	rts
22:	lea	CUSTOM+0x40,%a1
	move.w	#-1,0x34(%a1)
	jbra	26f
20:	lea	CUSTOM+0x40,%a1
26:	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	addq.l	#8,%a1
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.w	(%a0)+,-16(%a1)
	jbra	29f
21:	lea	CUSTOM+0x40,%a1
	move.l	(%a0)+,(%a1)
	addq.l	#8,%a1
	addq.l	#4,%a0
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	addq.l	#8,%a0
	move.w	(%a0)+,(%a1)
	jbra	29f
23:	lea	CUSTOM+0x40,%a1
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	subq.l	#8,%a0
24:	lea	CUSTOM+0x50,%a1
	lea	16(%a0),%a0
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	addq.l	#4,%a0
	move.l	(%a0)+,12(%a1)
	move.w	(%a0)+,(%a1)
	jbra	29f
25:	lea	CUSTOM+0x50,%a1
	lea	16(%a0),%a0
	move.l	(%a0)+,(%a1)+
	move.l	(%a0)+,(%a1)+
	addq.l	#8,%a0
	move.w	(%a0)+,(%a1)
29:	addq.l	#2,%a0
	cmpa.l	bq_lim,%a0		| cola circular
	jbne	30f
	movea.l	bq,%a0
30:	move.l	%a0,bq_rd
	rts

fchk:	tst.b	nflip			| a0 = siguiente nodo: se acaba de terminar alguna imagen pendiente?
	jbeq	9f
	cmpa.l	fmark,%a0
	jbne	4f
	st	fdone
4:	cmpi.b	#2,nflip
	jbcs	9f
	cmpa.l	fmark+4,%a0
	jbne	4f
	st	fdone+1
4:	cmpi.b	#3,nflip
	jbcs	9f
	cmpa.l	fmark+8,%a0
	jbne	9f
	st	fdone+2
9:	rts

| void bobp(plano*, con, img)   plano: seg*,fin,buf,rect*,P<<8   bd: datos.l ww.w x64.w y.w top.w bot.w
	.globl	bobp,bd
	.set	A0,52
bobp:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	subq.l	#4,%sp			| locales: 0.w lineas
	movea.l	A0(%sp),%a6
	movea.l	(%a6),%a0
	movea.l	12(%a6),%a2
	lea	CUSTOM,%a3
	move.l	bd+10,%d7		| top,bot
	swap	%d7			| bot,top
1:	cmpa.l	4(%a6),%a0
	jbcc	6f
	move.l	(%a0)+,%d1		| y0,y1
	move.l	(%a0)+,%d2		| S,linea
	addq.l	#4,%a0
	cmp.w	%d7,%d1
	jble	1b
	move.l	%d1,%d0
	swap	%d0
	swap	%d7
	cmp.w	%d7,%d0
	jbge	6f
	cmp.w	%d7,%d1
	jble	2f
	move.w	%d7,%d1
2:	swap	%d7
	move.w	%d0,%d3
	cmp.w	%d7,%d3
	jbge	3f
	move.w	%d7,%d3
3:	sub.w	%d3,%d1			| lineas
	add.w	%d3,%d2
	sub.w	%d0,%d2			| linea del anillo
	sub.w	bd+8,%d3		| linea del bob
	mulu.w	bd+4,%d3
	lsl.l	#3,%d3
	move.l	%d3,%d4
	add.l	bd,%d4			| A = mascara
	move.l	%d4,%d3
	add.l	A0+8(%sp),%d3		| B = imagen
	move.l	%d2,%d0
	swap	%d0			| S
	mulu.w	#448,%d2
	add.w	bd+6,%d0		| X
	moveq	#15,%d5
	and.w	%d0,%d5
	lsr.w	#4,%d0
	add.w	%d0,%d0
	andi.l	#0xffff,%d0
	add.l	%d0,%d2			| desplazamiento
	move.w	%d1,(%sp)
	move.w	%d5,%d0
	jbeq	4f
	ror.w	#4,%d0
	move.w	%d0,%d1
	swap	%d0
	move.w	%d1,%d0
	or.l	A0+4(%sp),%d0
	move.w	(%sp),%d5
	lsl.w	#8,%d5
	add.w	bd+4,%d5
	addq.w	#1,%d5
	moveq	#0,%d6
	move.b	%d5,%d6
	neg.w	%d6
	add.w	%d6,%d6
	addi.w	#112,%d6		| modulo D
	move.w	%d6,%d1
	swap	%d1
	move.w	#-2,%d1
	movea.l	%d1,%a4			| C,B
	ori.l	#0xfffe0000,%d6		| A,D
	move.l	#0xffff0000,%d1
	jbra	5f
4:	moveq	#0,%d0
	or.l	A0+4(%sp),%d0
	move.w	(%sp),%d5
	lsl.w	#8,%d5
	add.w	bd+4,%d5
	moveq	#0,%d6
	move.b	%d5,%d6
	neg.w	%d6
	add.w	%d6,%d6
	andi.l	#0xffff,%d6
	addi.w	#112,%d6
	move.l	%d6,%d1
	swap	%d1
	movea.l	%d1,%a4
	moveq	#-1,%d1
5:	move.l	%d2,(%a2)+		| rectangulo a restaurar
	move.w	%d5,(%a2)+
	move.w	16(%a6),(%a2)+
	add.l	8(%a6),%d2
	movea.l	dqw,%a5			| lista intermedia: plan() decide despues de donde se lee el fondo
	cmpa.l	dqlim,%a5
	jbcc	65f
	movem.l	%d0-%d4,(%a5)
	lea	20(%a5),%a5
	move.l	%d2,(%a5)+
	move.l	%a4,(%a5)+
	move.l	%d6,(%a5)+
	move.w	%d5,(%a5)+
	clr.w	(%a5)+
	move.l	%a5,dqw
	jbra	1b
65:	addq.w	#1,dropped
	jbra	1b
6:	move.l	%a2,12(%a6)
	addq.l	#4,%sp
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

| void tilc(dst8, src, tabla, paso, hflip): convierte un tile a 8 palabras largas (un byte por plano)
	.globl	tilc,tilb
tilc:	movem.l	%d2-%d5/%a2-%a3,-(%sp)
	movea.l	28(%sp),%a2
	movea.l	32(%sp),%a0
	movea.l	36(%sp),%a1
	movea.l	40(%sp),%a3
	moveq	#0,%d1
	moveq	#0,%d2
	moveq	#7,%d3
	moveq	#0,%d5			| fila anterior y su conversion
	tst.l	44(%sp)
	jbne	5f
1:	move.l	(%a0),%d0
	adda.l	%a3,%a0
	cmp.l	%d5,%d0
	jbeq	2f
	move.l	%d0,%d5
	moveq	#0,%d2
	.rept	4
	rol.l	#8,%d0
	move.b	%d0,%d1
	lsl.l	#2,%d2
	or.l	(%a1,%d1.l*4),%d2
	.endr
2:	move.l	%d2,(%a2)+
	dbra	%d3,1b
	movem.l	(%sp)+,%d2-%d5/%a2-%a3
	rts
5:	move.l	(%a0),%d0
	adda.l	%a3,%a0
	cmp.l	%d5,%d0
	jbeq	6f
	move.l	%d0,%d5
	moveq	#0,%d2
	.rept	4
	move.b	%d0,%d1
	lsr.l	#8,%d0
	lsl.l	#2,%d2
	or.l	(%a1,%d1.l*4),%d2
	.endr
6:	move.l	%d2,(%a2)+
	dbra	%d3,5b
	movem.l	(%sp)+,%d2-%d5/%a2-%a3
	rts
| void tilb(dst, src8): lo escribe en la pantalla (4 planos entrelazados de 112 bytes)
	.macro	TROW o
	move.l	(%a1)+,%d0
	move.b	%d0,\o+336(%a2)
	lsr.l	#8,%d0
	move.b	%d0,\o+224(%a2)
	lsr.l	#8,%d0
	move.b	%d0,\o+112(%a2)
	lsr.w	#8,%d0
	move.b	%d0,\o(%a2)
	.endm
tilb:	move.l	%a2,-(%sp)
	movea.l	8(%sp),%a2
	movea.l	12(%sp),%a1
	TROW	0
	TROW	448
	TROW	896
	TROW	1344
	TROW	1792
	TROW	2240
	TROW	2688
	TROW	3136
	movea.l	(%sp)+,%a2
	rts

| void tilb2(dst, a8, b8): dos tiles contiguos, de 16 en 16 bits
	.globl	tilb2
tilb2:	movem.l	%d2-%d4/%a2,-(%sp)
	movea.l	20(%sp),%a2
	movea.l	24(%sp),%a0
	movea.l	28(%sp),%a1
	move.l	#0x00ff00ff,%d3
	moveq	#7,%d4
1:	move.l	(%a0)+,%d0		| a0a1a2a3
	move.l	(%a1)+,%d1		| b0b1b2b3
	move.l	%d1,%d2
	lsr.l	#8,%d2
	eor.l	%d0,%d2
	and.l	%d3,%d2
	eor.l	%d2,%d0			| a0b0a2b2
	lsl.l	#8,%d2
	eor.l	%d2,%d1			| a1b1a3b3
	move.w	%d0,224(%a2)
	swap	%d0
	move.w	%d0,(%a2)
	move.w	%d1,336(%a2)
	swap	%d1
	move.w	%d1,112(%a2)
	lea	448(%a2),%a2
	dbra	%d4,1b
	movem.l	(%sp)+,%d2-%d4/%a2
	rts

| void nodeput(nodo*): encola un blit ya preparado
	.globl	nodeput
nodeput: movem.l %a2-%a3,-(%sp)
	movea.l	12(%sp),%a0
	movea.l	bq_wr,%a2
	movea.l	%a2,%a3
	.rept	9
	move.l	(%a0)+,(%a3)+
	.endr
	cmpa.l	bq_lim,%a3
	jbne	1f
	movea.l	bq,%a3
1:	move.l	bq_rd,%d0		| llena? (si el blitter va por una lista de dibujos cuenta el punto de vuelta)
	cmp.l	bq,%d0
	jbcs	3f
	cmp.l	bq_lim,%d0
	jbcs	4f
3:	move.l	dqret,%d0
4:	cmp.l	%d0,%a3
	jbeq	1b
	move.w	#0x2700,%sr
	move.l	%a3,bq_wr
	tst.b	blt_run
	jbne	2f
	st	blt_run
	movea.l	bq_rd,%a0
	jbsr	bltgo
2:	move.w	#0x2000,%sr
	movem.l	(%sp)+,%a2-%a3
	rts

| void tilb4(dst, tcent*[4]): cuatro tiles contiguos, de 32 en 32 bits (traspone 4x4 octetos)
	.globl	tilb4
tilb4:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	movea.l	48(%sp),%a2
	movea.l	52(%sp),%a0
	movem.l	(%a0),%a3-%a6
	addq.l	#8,%a3
	addq.l	#8,%a4
	addq.l	#8,%a5
	addq.l	#8,%a6
	move.l	#0x00ff00ff,%d7
	moveq	#7,%d6
1:	move.l	(%a3)+,%d0
	move.l	(%a4)+,%d1
	move.l	(%a5)+,%d2
	move.l	(%a6)+,%d3
	move.l	%d1,%d4
	lsr.l	#8,%d4
	eor.l	%d0,%d4
	and.l	%d7,%d4
	eor.l	%d4,%d0
	lsl.l	#8,%d4
	eor.l	%d4,%d1
	move.l	%d3,%d4
	lsr.l	#8,%d4
	eor.l	%d2,%d4
	and.l	%d7,%d4
	eor.l	%d4,%d2
	lsl.l	#8,%d4
	eor.l	%d4,%d3
	swap	%d2
	move.w	%d0,%d4
	move.w	%d2,%d0
	move.l	%d0,(%a2)
	move.w	%d4,%d2
	swap	%d3
	move.w	%d1,%d5
	move.w	%d3,%d1
	move.l	%d1,112(%a2)
	swap	%d2
	move.w	%d5,%d3
	move.l	%d2,224(%a2)
	swap	%d3
	move.l	%d3,336(%a2)
	lea	448(%a2),%a2
	dbra	%d6,1b
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

x_level3:
	movem.l	%d0/%a0-%a1,-(%sp)
	move.w	CUSTOM+0x1e,%d0		| una sola lectura para las dos causas
	btst	#6,%d0
	jbeq	3f
	move.w	#0x0040,CUSTOM+0x9c
	tst.b	blt_run
	jbeq	3f
	cmpi.b	#4,cputype		| con escrituras aplazadas puede ser una interrupcion vieja
	jbcs	7f
	btst	#6,CUSTOM+0x02
	jbne	3f
7:	movea.l	bq_rd,%a0
	jbsr	fchk
2:	cmpa.l	bq_wr,%a0
	jbeq	1f
	jbsr	bltgo
	jbra	3f
1:	clr.b	blt_run
3:	btst	#5,%d0
	jbne	4f
	movem.l	(%sp)+,%d0/%a0-%a1
	rte
4:	movem.l	(%sp)+,%d0/%a0-%a1
	movem.l	%d0-%d7/%a0-%a1,-(%sp)
	lea	CUSTOM,%a1
	move.w	#0x0020,0x9c(%a1)
	addq.w	#1,vblcnt
	tst.b	nflip			| imagen nueva lista? (cola de hasta tres)
	jbeq	5f
	tst.b	medio
	jbeq	11f
	tst.b	gracia
	jbeq	13f
	subq.b	#1,gracia
13:	tst.b	fdone			| 25/30 fijas: cada imagen se ensena a un retardo constante de su paso
	jbeq	5f
	move.w	vblcnt,%d1
	sub.w	fage,%d1
	cmp.w	reten,%d1
	jbeq	9f
	jblt	5f
	tst.b	gracia			| pantalla recien cargada: aun no cuenta
	jbne	9f
	cmpi.w	#8,%d1			| llego tarde: el retardo crece (hasta 4) y ya no se nota. Una carga no cuenta
	jbgt	9f
	cmpi.w	#4,%d1
	jble	12f
	moveq	#4,%d1
12:	move.w	%d1,reten
	jbra	9f
11:	tst.b	fdone
	jbne	8f
	move.b	pacing,pace		| no llega a tiempo: durante un rato se trabaja con dos cuadros de margen
	jbra	5f
8:	tst.b	pace
	jbeq	9f
	subq.b	#1,pace
	move.w	vblcnt,%d1
	sub.w	fage,%d1
	cmpi.w	#2,%d1
	jbcs	5f			| lista antes de tiempo: mostrarla ya haria que faltase la siguiente
9:	move.l	fcop,0x80(%a1)
	move.w	%d0,0x88(%a1)
	move.l	fage+2,fage
	move.l	fcop+4,fcop
	move.l	fcop+8,fcop+4
	move.l	fmark+4,fmark
	move.l	fmark+8,fmark+4
	move.w	fdone+1,fdone
	clr.b	fdone+2
	subq.b	#1,nflip
	addq.w	#1,shown
	move.w	vblcnt,cuando		| solo para medir
	tst.b	bwait
	jbeq	5f
	clr.b	bwait
	movea.l	bq_rd,%a0
	jbsr	bltgo
	lea	CUSTOM,%a1
5:	tst.b	pal50			| a 50 Hz el juego sigue a 60 pasos: uno de cada cinco cuadros lleva dos
	jbeq	1f
	addq.b	#1,fase
	cmpi.b	#5,fase
	jbcs	1f
	clr.b	fase
	cmpi.b	#8,lag
	jbcc	1f
	addq.b	#1,lag
1:	tst.b	vbusy
	jbne	6f
	tst.b	sndbusy			| no se entra al juego desde dentro del sonido
	jbne	8f
	tst.b	gram+0x906e
	jbne	6f
	st	vbusy
	tst.b	lag			| hay otro paso detras: se dibuja ese
	jbeq	1f
	st	late
1:	movem.l	(%sp)+,%d0-%d7/%a0-%a1
	move.w	#0x2000,%sr
	jmp	rom0+0x47c
6:	cmpi.b	#8,lag			| la logica no ha acabado: queda un paso pendiente
	jbcc	7f
	st	wlate
	jbra	9f
8:	cmpi.b	#8,lag
	jbcc	7f
9:	addq.b	#1,lag
7:	movem.l	(%sp)+,%d0-%d7/%a0-%a1
	rte

| bucle principal
	.globl	x_idle
x_idle:	move.w	#0x2000,%sr
1:	tst.b	lag
	jbne	2f
	jsr	rom0+0x404
	jbra	1b
2:	move.w	#0x2700,%sr
	tst.b	vbusy
	jbne	x_idle
	subq.b	#1,lag
	st	vbusy
	move.l	%d0,-(%sp)		| cuadro al que corresponde este paso
	moveq	#0,%d0
	move.b	lag,%d0
	neg.w	%d0
	add.w	vblcnt,%d0
	move.w	%d0,stepv
	move.l	(%sp)+,%d0
	move.b	wlate,late
	clr.b	wlate
	tst.b	bigmem			| con triple bufer un retraso menor de un cuadro se absorbe
	jbeq	4f
	clr.b	late
4:
	tst.b	lag			| quedan mas pasos detras: este tampoco se dibuja
	jbeq	3f
	st	late
3:	clr.w	-(%sp)
	pea	x_idle
	move.w	#0x2000,-(%sp)
	move.w	#0x2000,%sr
	jmp	rom0+0x47c

| llamado desde el VBlank del juego tras sus transferencias (sustituye a jsr afa6)
	.globl	x_commit_hook
x_commit_hook:
	st	sndinit
	jsr	rom0+0xafa6
	movem.l	%d0-%d7/%a0-%a6,-(%sp)
	addq.w	#1,steps
	tst.b	medio
	jbne	10f
	tst.b	late
	jbeq	1f
	clr.b	late
	addq.b	#1,skipd		| paso de recuperacion: no se dibuja (max. 7 seguidos)
	cmpi.b	#8,skipd
	jbcs	2f
1:	clr.b	skipd
	move.l	%sp,gamesp		| pila propia: la del juego tiene variables debajo
	lea	mystack_end,%sp
	jbsr	render
	movea.l	gamesp,%sp
2:	movem.l	(%sp)+,%d0-%d7/%a0-%a6
	clr.b	vbusy
	rts
| 25/30 fijas: solo se dibujan los pasos de los cuadros pares
10:	clr.b	late
	moveq	#0,%d1
	move.w	#0x2700,%sr
	move.w	vblcnt,%d0
	move.b	lag,%d1
	move.w	#0x2000,%sr
	sub.w	%d1,%d0			| cuadro al que corresponde este paso
	btst	#0,%d0
	jbne	2b
	move.w	%d0,%d2
	sub.w	ultimo,%d2
	jble	2b			| a 50 Hz un cuadro puede llevar dos pasos: ya se dibujo
	cmpi.w	#3,%d1			| demasiado atras: se salta
	jbcs	12f
	addq.b	#1,skipd
	cmpi.b	#4,skipd
	jbcs	2b
12:	move.w	%d0,ultimo
	move.w	%d0,stepv
	jbra	1b
	.skip	6			| que el codigo de detras conserve su alineacion: el 68030 lo nota

| ------------------------------------------------ teclado
x_level2:
	movem.l	%d0-%d1/%a0,-(%sp)
	move.w	#0x0008,CUSTOM+0x9c
	btst	#3,0xbfed01
	jbeq	9f
	moveq	#0,%d0
	move.b	0xbfec01,%d0
	bset	#6,0xbfee01
	not.b	%d0
	ror.b	#1,%d0
	move.b	%d0,%d1
	andi.w	#0x7f,%d0
	lea	keymap,%a0
	tst.b	%d1
	spl	(%a0,%d0.w)
	moveq	#3,%d1			| acuse: 85 us
1:	move.b	CUSTOM+6,%d0
2:	cmp.b	CUSTOM+6,%d0
	jbeq	2b
	dbra	%d1,1b
	bclr	#6,0xbfee01
9:	move.w	#0x0008,CUSTOM+0x9c
	movem.l	(%sp)+,%d0-%d1/%a0
	rte

| ------------------------------------------------ mandos
| el juego espera en 9060: actuales (SACBRLDU), nuevos
	.globl	x_pads
x_pads:	movem.l	%d0-%d4/%a0-%a2,-(%sp)
	jbsr	read_pad		| en C: devuelve SACBRLDU en d0
	lea	gram+0x9060,%a0
	jbsr	padst
	moveq	#0,%d0
	lea	gram+0x9062,%a0
	jbsr	padst
| truco: ARRIBA mantenido al pulsar START en el titulo o en el menu
	move.w	gram+0x9060,%d0		| actuales, nuevos
	andi.w	#0x0180,%d0
	cmpi.w	#0x0180,%d0
	seq	%d0
	move.w	gram+0x9002,%d1
	cmpi.w	#3,%d1
	jbcc	1f
	move.b	%d0,truco
1:	cmpi.w	#4,%d1
	jbne	2f
	cmpi.w	#6,gram+0x9004
	jbne	2f
	tst.b	%d0
	jbeq	2f
	st	truco
	clr.w	gram+0x9010		| el cursor pudo moverse: siempre 1P START
2:	cmpi.w	#9,%d1
	jbne	3f
	tst.b	truco
	jbeq	3f
	move.w	#9,gram+0xfb2e		| vidas (BCD)
3:	movem.l	(%sp)+,%d0-%d4/%a0-%a2
	rts
| sustituye a move.w 9c10,d1 en la rutina que resta d0 (dano > 0, cura < 0) de la vida
	.globl	x_vida
x_vida:	move.w	gram+0x9c10,%d1
	tst.b	truco
	jbeq	1f
	tst.w	%d0
	jble	1f
	add.w	%d0,%d1
1:	rts
| aplica la configuracion de botones del juego y calcula pulsaciones nuevas
padst:	cmpi.w	#9,gram+0x9002
	jbne	5f
	move.b	%d0,%d2
	andi.b	#0x8f,%d0
	lea	gram+0x9068,%a1
	btst	#6,%d2
	jbeq	1f
	or.b	(%a1),%d0
1:	btst	#4,%d2
	jbeq	2f
	or.b	1(%a1),%d0
2:	btst	#5,%d2
	jbeq	5f
	or.b	2(%a1),%d0
5:	move.b	(%a0),%d1
	eor.b	%d0,%d1
	move.b	%d0,(%a0)
	and.b	%d0,%d1
	move.b	%d1,1(%a0)
	clr.w	4(%a0)
	rts

| ------------------------------------------------ variables
	.bss
	.globl	regs,cram,vsram,evp,curline,paldirty,bq_rd,bq_wr,blt_run,nflip,fcop,fmark,fdone,chiplo,chiphi
	.globl	bigmem,keymap,steps,shown,cputype,vblcnt,late,lag,sndinit,crashpc,crashvec,crashregs,inhint,sndbus
	.balign	4
regs:	.ds.w	32
cram:	.ds.w	64
vsram:	.ds.w	64
evp:	.ds.l	1
bq_rd:	.ds.l	1
bq_wr:	.ds.l	1
fcop:	.ds.l	4
fmark:	.ds.l	4
chiplo:	.ds.l	1
chiphi:	.ds.l	1
crashpc: .ds.l	1
crashregs: .ds.l 16
crashvec: .ds.w	1
sndbus:	.ds.w	130
	.balign	4
bd:	.ds.l	4
gamesp:	.ds.l	1
mystack: .ds.b	4096
mystack_end:
cmdhi:	.ds.w	1
vaddr:	.ds.w	1
vcode:	.ds.w	1
curline: .ds.w	1
vblcnt:	.ds.w	1
steps:	.ds.w	1
shown:	.ds.w	1
pend:	.ds.b	1
inhint:	.ds.b	1
paldirty: .ds.b	1
blt_run: .ds.b	1
nflip:	.ds.b	1
fdone:	.ds.b	4
vbusy:	.ds.b	1
lag:	.ds.b	1
late:	.ds.b	1
wlate:	.ds.b	1
skipd:	.ds.b	1
cputype: .ds.b	1
	.even
dqret:	.ds.l	1
	.globl	stepv,fage,pacing
stepv:	.ds.w	1
fage:	.ds.w	4
pace:	.ds.b	1
bwait:	.ds.b	1
pacing:	.ds.b	1
	.globl	pal50,truco,medop,medio,reten,ultimo,cuando
cuando:	.ds.w	1
reten:	.ds.w	1
ultimo:	.ds.w	1
medop:	.ds.b	1
medio:	.ds.b	1
	.globl	gracia
gracia:	.ds.b	1
	.even
truco:	.ds.b	2
pal50:	.ds.b	1
fase:	.ds.b	1
	.even
bigmem:	.ds.b	1
sndinit: .ds.b	1
	.balign	4
keymap:	.ds.b	128
