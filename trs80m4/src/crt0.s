	;; Start-up for a TRS-80 Model 4 program (/CMD) under LS-DOS 6.
	;;
	;; LS-DOS loads a /CMD file's blocks where they say and jumps to its
	;; transfer address; user programs start at 0x3000. This is the whole
	;; C runtime: our own stack, the two memory fixups C needs (zero the
	;; uninitialised data, copy initialised data out of the program), and
	;; the way back to LS-DOS (its @EXIT service call) when main() returns.
	;;
	;; Link this file FIRST so `init` is at 0x3000, the program's entry.

	.module crt0
	.globl	_main

	.globl	s__DATA
	.globl	l__DATA
	.globl	s__INITIALIZED
	.globl	s__INITIALIZER
	.globl	l__INITIALIZER

	.area	_CODE
init::
	ld	(dos_sp), sp		; LS-DOS's stack, for the way back
	ld	sp, #0xE000		; ours: well below LS-DOS's HIGH$
	call	gsinit
	call	_main
	;; main() returning, or dos_exit() from anywhere (BREAK): back to
	;; LS-DOS on its own stack, by its @EXIT service call.
_dos_exit::
	ld	sp, (dos_sp)
	ld	hl, #0			; return code: no error
	ld	a, #22			; @EXIT
	rst	0x28			; LS-DOS service call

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

	.area	_DATA
dos_sp:	.ds	2

	.area	_GSINIT
gsinit::
	;; Zero _DATA: SDCC puts every uninitialised global and static there,
	;; and the loader doesn't clear the memory they land in.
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
