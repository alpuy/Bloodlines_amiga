| bootblock: lee la imagen con trackdisk.device mostrando una barra y salta al cargador
	.text
	.ascii	"DOS\0"
	.long	0,880
	bra.s	start
	.balign	4
size:	.long	0			| 16: tamano de la imagen (lo pone el empaquetador)
	.set	CUSTOM,0xdff000
start:	movea.l	%a1,%a4			| IOStdReq
	move.l	size(%pc),%d7
	addi.l	#511,%d7
	andi.w	#-512,%d7
	move.l	%d7,%d0
	moveq	#2,%d1
	jsr	-198(%a6)		| AllocMem chip
	tst.l	%d0
	beq	err
	movea.l	%d0,%a3			| destino
	move.l	#400,%d0
	moveq	#2,%d1
	jsr	-198(%a6)
	tst.l	%d0
	beq	err
	movea.l	%d0,%a2			| lista del copper con la barra
	movea.l	%d0,%a0
	move.l	#0x01000000,(%a0)+
	move.l	#0x01060c00,(%a0)+
	move.l	#0x01800000,(%a0)+
	move.w	#0x9041,%d1
	moveq	#7,%d2
1:	move.w	%d1,(%a0)+
	move.w	#0xfffe,(%a0)+
	move.l	#0x01800b22,(%a0)+
	move.w	%d1,(%a0)+
	move.w	#0xfffe,(%a0)+
	move.l	#0x01800211,(%a0)+
	move.w	%d1,%d0
	move.b	#0xc1,%d0
	move.w	%d0,(%a0)+
	move.w	#0xfffe,(%a0)+
	move.l	#0x01800000,(%a0)+
	addi.w	#0x100,%d1
	dbra	%d2,1b
	moveq	#-2,%d0
	move.l	%d0,(%a0)+
	move.l	%a2,CUSTOM+0x80
	move.w	%d0,CUSTOM+0x88
	move.w	#0x8280,CUSTOM+0x96
	moveq	#0,%d6			| leido
2:	move.l	%d7,%d0
	sub.l	%d6,%d0
	beq.s	5f
	cmpi.l	#11264,%d0
	bls.s	3f
	move.l	#11264,%d0
3:	movea.l	%a4,%a1
	move.w	#2,28(%a1)		| CMD_READ
	move.l	%d0,36(%a1)
	lea	(%a3,%d6.l),%a0
	move.l	%a0,40(%a1)
	move.l	%d6,%d1
	addi.l	#1024,%d1
	move.l	%d1,44(%a1)
	add.l	%d0,%d6
	jsr	-456(%a6)		| DoIO
	tst.b	%d0
	bne.s	err
	move.l	%d6,%d0			| avance de la barra: 0x41..0xc1
	lsl.l	#6,%d0
	divu.l	%d7,%d0
	add.w	%d0,%d0
	addi.b	#0x41,%d0
	lea	12+9(%a2),%a0
	moveq	#7,%d1
4:	move.b	%d0,(%a0)
	lea	24(%a0),%a0
	dbra	%d1,4b
	bra.s	2b
5:	jmp	(%a3)
err:	move.w	#0xc00,CUSTOM+0x180
	bra.s	err
