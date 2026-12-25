| Cargador comun: es el principio del ejecutable de disco duro y de los datos del disquete.
| Comprueba la maquina, apaga el sistema, se traslada al final de la chip RAM, expande el programa
| y, si hay memoria fast, lo reubica alli. Independiente de posicion.
	.text
	.globl	_start
	.set	CUSTOM,0xdff000
_start:	bra.w	main
| cabecera que rellena el empaquetador (desplazamientos desde _start)
hdr:	.long	0	| 4  bloque LZ4 del juego -> 0
	.long	0	| 8  bloque LZ4 del motor -> 0x122000
	.long	0	| 12 tabla de reubicacion
	.long	0	| 16 tamano total (multiplo de 4)
	.long	0	| 20 tamano del motor
	.long	0	| 24 fin de la BSS del motor
	.long	1	| 28 refresco: bit 0 = 50 Hz (si no, 60), bit 1 = mitad de imagenes, 25 o 30 (lo elige el parcheador)
	.set	C1,4
	.set	C2,8
	.set	RL,12
	.set	TOT,16
	.set	PSZ,20
	.set	FIN,24
	.set	HZ,28
main:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	movea.l	4.w,%a6
	lea	mcpu(%pc),%a3
	btst	#1,297(%a6)		| AttnFlags: 68020+
	beq	fail
	lea	maga(%pc),%a3
	move.w	CUSTOM+0x7c,%d0
	cmpi.b	#0xf8,%d0
	bne	fail
	lea	mram(%pc),%a3
	cmpi.l	#0x200000,62(%a6)
	bcs	fail
| tipo de CPU
	moveq	#6,%d5
	move.w	296(%a6),%d0
	tst.b	%d0
	bmi.s	1f
	moveq	#4,%d5
	btst	#3,%d0
	bne.s	1f
	moveq	#3,%d5
	btst	#2,%d0
	bne.s	1f
	moveq	#2,%d5
| memoria fast: un tramo con sitio desde un multiplo de 64 KB
1:	moveq	#0,%d6			| base
	movea.l	322(%a6),%a0
2:	move.l	(%a0),%d0
	beq.s	4f
	btst	#2,15(%a0)
	beq.s	3f
	move.l	20(%a0),%d1
	addi.l	#0xffff,%d1
	clr.w	%d1
	move.l	hdr+FIN-4(%pc),%d2
	addi.l	#0x80000,%d2
	add.l	%d1,%d2
	cmp.l	24(%a0),%d2
	bhi.s	3f
	move.l	%d1,%d6
	bra.s	4f
3:	movea.l	%d0,%a0
	bra.s	2b
4:	jsr	-150(%a6)		| SuperState
	move.w	#0x2700,%sr
	lea	CUSTOM,%a5
5:	btst	#6,2(%a5)
	bne.s	5b
	move.w	#0x7fff,%d0
	move.w	%d0,0x9a(%a5)
	move.w	%d0,0x9c(%a5)
	move.w	%d0,0x96(%a5)
	move.w	#0,0x180(%a5)
	move.b	#0x7f,0xbfed01
	move.b	#0x7f,0xbfdd00
	move.b	#0xff,0xbfd100		| motores de disquete parados
	move.b	#0x87,0xbfd100
	nop
	move.b	#0xff,0xbfd100
	moveq	#0,%d0
| caches y MMU fuera: las tablas de la MMU pueden estar donde va el programa
	cmpi.b	#4,%d5
	bcs.s	6f
	.word	0xf4f8			| cpusha bc
	movec	%d0,%cacr
	nop
	.word	0xf4d8			| cinva bc
	move.l	#0x0000c040,%d1		| 16 MB bajos sin cache de datos
	.word	0x4e7b,0x1006		| dtt0
	move.l	#0x0000c000,%d1
	.word	0x4e7b,0x1004		| itt0
	move.l	#0x00ffc000,%d1		| resto: escritura directa
	.word	0x4e7b,0x1007		| dtt1
	.word	0x4e7b,0x1005		| itt1
	.word	0x4e7b,0x0003		| tc
	.word	0xf518			| pflusha
	bra.s	7f
6:	move.l	#0x0808,%d1
	movec	%d1,%cacr
	cmpi.b	#3,%d5
	bne.s	7f
	lea	zero(%pc),%a0
	.word	0xf010,0x4000		| pmove (a0),tc
7:	movec	%d0,%vbr
| traslado al final de la chip: el copiador va a 0x100
	lea	_start(%pc),%a0
	move.l	hdr+TOT-4(%pc),%d0
	lea	0x200000,%a1
	suba.l	%d0,%a1
	lea	mover(%pc),%a2
	lea	0x100.w,%a3
	moveq	#(movend-mover)/2-1,%d1
8:	move.w	(%a2)+,(%a3)+
	dbra	%d1,8b
	move.l	#stage2-_start,%d4
	lea	0x7f0.w,%sp
	jmp	0x100.w
mover:	move.l	%a1,%d7			| d7 = nuevo _start
	lsr.l	#2,%d0
	cmpa.l	%a0,%a1
	beq.s	4f
	bcs.s	2f
	lea	(%a0,%d0.l*4),%a0
	lea	(%a1,%d0.l*4),%a1
1:	move.l	-(%a0),-(%a1)
	subq.l	#1,%d0
	bne.s	1b
	bra.s	4f
2:	move.l	(%a0)+,(%a1)+
	subq.l	#1,%d0
	bne.s	2b
4:	cmpi.b	#4,%d5
	bcc.s	5f
	move.l	#0x0809,%d1		| 020/030: cache de instrucciones limpia
	movec	%d1,%cacr
5:	movea.l	%d7,%a4
	jmp	(%a4,%d4.l)
movend:
| ------------------------------------------------ ya arriba: a4=_start d5=cpu d6=base fast
stage2:	movea.l	%a4,%sp			| la pila crece hacia el hueco libre
	moveq	#1,%d0
	and.l	HZ(%a4),%d0
	lsl.w	#5,%d0
	move.w	%d0,0x1dc(%a5)		| BEAMCON0: PAL o NTSC, sea cual sea la maquina
	movea.l	%a4,%a0
	adda.l	C1(%a4),%a0
	movea.l	%a4,%a2
	adda.l	C2(%a4),%a2
	suba.l	%a1,%a1
	bsr	unlz
| el motor se expande donde esta el cargador: este se muda al final del bloque del juego, ya gastado
	move.l	C1(%a4),%d1
	move.l	C2(%a4),%d0
	sub.l	%d1,%d0
	andi.w	#-4,%d0
	sub.l	%d0,C2(%a4)
	sub.l	%d0,RL(%a4)
	movea.l	%a4,%a0
	adda.l	%d0,%a4
	movea.l	%a4,%a1
	movea.l	%a4,%sp
	lsr.l	#2,%d1
1:	move.l	(%a0)+,(%a1)+
	subq.l	#1,%d1
	bne.s	1b
	jmp	(2f-_start,%a4)
2:	movea.l	%a4,%a0
	adda.l	C2(%a4),%a0
	movea.l	%a4,%a2
	adda.l	RL(%a4),%a2
	lea	0x122000,%a1
	bsr	unlz
	move.l	FIN(%a4),%d0
	moveq	#0,%d1
	move.l	%d6,%d2
	beq.s	8f
| reubicacion: palabra alta += base>>16
	swap	%d2
	movea.l	%a4,%a0
	adda.l	RL(%a4),%a0
	suba.l	%a1,%a1
1:	moveq	#0,%d0
	move.b	(%a0)+,%d0
	bne.s	2f
	moveq	#3,%d1
3:	lsl.l	#8,%d0
	move.b	(%a0)+,%d0
	dbra	%d1,3b
	tst.l	%d0
	beq.s	4f
2:	lea	(%a1,%d0.l*2),%a1
	add.w	%d2,(%a1)
	bra.s	1b
4:	suba.l	%a0,%a0			| copia a fast (la de chip queda: voces digitales y datos que el juego lee con punteros sin reubicar)
	movea.l	%d6,%a1
	move.l	PSZ(%a4),%d0
	addi.l	#0x122003,%d0
	lsr.l	#2,%d0
5:	move.l	(%a0)+,(%a1)+
	subq.l	#1,%d0
	bne.s	5b
	move.l	#0x100000,%d0
	moveq	#1,%d1
8:	movea.l	%d0,%a0
	btst	#0,HZ+3(%a4)
	beq.s	7f
	addq.l	#2,%d1
7:	btst	#1,HZ+3(%a4)
	beq.s	7f
	addq.l	#4,%d1
7:
	lea	0x1ffd00,%a1
	movea.l	%d6,%a2
	adda.l	#0x122000,%a2
| caches definitivas
	move.l	#0x2909,%d2		| 020: solo cuenta el bit 0; 030: datos (con write-allocate) e instrucciones, sin rafagas
	cmpi.b	#4,%d5
	bcs.s	9f
	.word	0xf4d8			| cinva bc
	move.l	#0x80008000,%d2
	cmpi.b	#6,%d5
	bne.s	9f
	moveq	#1,%d2
	.word	0x4e7b,0x2808		| pcr: superescalar
	move.l	#0x80c08000,%d2
9:	movec	%d2,%cacr
	move.l	%d5,%d0
	jmp	(%a2)

| unlz: bloque LZ4 a0..a2 -> a1
unlz:	moveq	#0,%d0
	move.b	(%a0)+,%d0
	move.l	%d0,%d1
	lsr.w	#4,%d1
	beq.s	3f
	cmpi.b	#15,%d1
	bne.s	2f
	bsr.s	xlen
2:	move.b	(%a0)+,(%a1)+
	subq.l	#1,%d1
	bne.s	2b
3:	cmpa.l	%a2,%a0
	bcc.s	9f
	moveq	#0,%d2
	move.b	1(%a0),%d2
	lsl.w	#8,%d2
	move.b	(%a0),%d2
	addq.l	#2,%a0
	movea.l	%a1,%a3
	suba.l	%d2,%a3
	moveq	#15,%d1
	and.l	%d0,%d1
	cmpi.b	#15,%d1
	bne.s	5f
	bsr.s	xlen
5:	addq.l	#4,%d1
6:	move.b	(%a3)+,(%a1)+
	subq.l	#1,%d1
	bne.s	6b
	bra.s	unlz
9:	rts
xlen:	moveq	#0,%d3
1:	move.b	(%a0)+,%d3
	add.l	%d3,%d1
	cmpi.b	#255,%d3
	beq.s	1b
	rts

| ------------------------------------------------ maquina no valida
fail:	lea	dosn(%pc),%a1
	moveq	#0,%d0
	jsr	-552(%a6)		| OpenLibrary
	tst.l	%d0
	beq.s	3f
	movea.l	%d0,%a6
	jsr	-60(%a6)		| Output
	move.l	%d0,%d1
	beq.s	2f
	move.l	%a3,%d2
	moveq	#-1,%d3
1:	addq.l	#1,%d3
	tst.b	(%a3)+
	bne.s	1b
	jsr	-48(%a6)		| Write
2:	movea.l	%a6,%a1
	movea.l	4.w,%a6
	jsr	-414(%a6)		| CloseLibrary
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	moveq	#20,%d0
	rts
3:	move.w	#0xc00,CUSTOM+0x180	| desde disquete: pantalla roja
	bra.s	3b
zero:	.long	0
dosn:	.asciz	"dos.library"
mcpu:	.asciz	"Hace falta un 68020 o superior.\n"
maga:	.asciz	"Hace falta el chipset AGA (Amiga 1200).\n"
mram:	.asciz	"Hacen falta 2 MB de chip RAM.\n"
	.balign	4
