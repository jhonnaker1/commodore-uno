	;; Start-up for the ADAM program, loaded at 0100h by the boot block
	;; (boot.s) with EOS still in the top of memory.
	;;
	;; The program starts with a little header tools/mkadam.py fills in:
	;; the image's length and the sum of its bytes (counting the sum's own
	;; two bytes as 0), so the program can check it was loaded whole.
	;; Then: interrupts off for good (EOS doesn't need them, and the VDP's
	;; goes to the NMI, which the program keeps off), our own stack below
	;; EOS's file buffers (D390h up), and C's two memory fixups.
	;;
	;; Link this file FIRST so the header is at 0100h.

	.module crt0
	.globl	_main

	.globl	s__DATA
	.globl	l__DATA
	.globl	s__INITIALIZED
	.globl	s__INITIALIZER
	.globl	l__INITIALIZER

	.area	_CODE
	jp	init
_image_len::
	.dw	0			; patched by mkadam.py
_image_sum::
	.dw	0			; patched by mkadam.py
init:
	di
	ld	sp, #0xD390
	ld	hl, #0x45ED		; RETN at the NMI's address, in case
	ld	(0x0066), hl
	call	gsinit
	call	_main
halt:
	jr	halt

	.area	_HOME
	.area	_CODE
	.area	_INITIALIZER
	.area	_GSINIT
	.area	_GSFINAL

	.area	_DATA
	.area	_INITIALIZED
	.area	_BSEG
	.area	_BSS
	.area	_HEAP

	.area	_GSINIT
gsinit::
	;; Zero _DATA: SDCC puts every uninitialised global and static there,
	;; and nothing clears the memory they land in.
	ld	bc, #l__DATA
	ld	a, b
	or	a, c
	jr	Z, gsinit_init
	ld	hl, #s__DATA
	ld	(hl), #0
	dec	bc
	ld	a, b
	or	a, c
	jr	Z, gsinit_init
	ld	e, l
	ld	d, h
	inc	de
	ldir
gsinit_init:
	;; Copy initialised data from where it was loaded to where it lives.
	ld	bc, #l__INITIALIZER
	ld	a, b
	or	a, c
	jr	Z, gsinit_done
	ld	de, #s__INITIALIZED
	ld	hl, #s__INITIALIZER
	ldir
gsinit_done:
	.area	_GSFINAL
	ret
