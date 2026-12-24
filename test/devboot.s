| bootblock de pruebas: apaga el sistema y espera a que el arnes copie el programa y ponga la marca
	.text
	.ascii	"DOS\0"
	.long	0,880
start:	move.l	4.w,%a6
	jsr	-150(%a6)		| SuperState
	lea	0xdff000,%a5
	move.w	#0x7fff,0x9a(%a5)
	move.w	#0x7fff,0x9c(%a5)
	move.w	#0x7fff,0x96(%a5)
	move.w	#0x2700,%sr
	move.b	#0x7f,0xbfed01
	move.b	#0x7f,0xbfdd00
	moveq	#0,%d0
	movec	%d0,%vbr
	lea	0x1ffff0,%a0
	clr.l	(%a0)
	lea	1f(%pc),%a1
	lea	0x1fff00,%a2
	moveq	#31,%d0
2:	move.w	(%a1)+,(%a2)+
	dbra	%d0,2b
	jmp	0x1fff00
1:	move.l	#0x52454459,0x1ffff4	| 'REDY'
3:	cmp.l	#0x474f474f,(%a0)	| 'GOGO'
	bne.s	3b
	move.l	8(%a0),%d0		| CACR que pone el arnes: el mismo que deja src/loader.S
	movec	%d0,%cacr
	move.l	12(%a0),%a1
	jmp	(%a1)
