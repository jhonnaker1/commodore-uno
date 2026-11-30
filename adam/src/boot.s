	;; The ADAM's boot block: block 0 of the disk or data pack.
	;;
	;; At power on (or computer reset) EOS finds the first drive with
	;; media in it (disk 1, disk 2, data drive 1, data drive 2), saves
	;; its device number at FD6Fh, loads block 0 at C800h and jumps
	;; there, with EOS itself left in the top of memory. This loads the
	;; program's blocks, 1 to nblocks, from that same device into memory
	;; from 0100h on, with EOS's READ BLOCK, and starts it at 0100h.
	;; tools/mkadam.py writes nblocks in.
	;;
	;; Lower memory is the ADAM's own RAM by now (EOS's choice), which
	;; is where AdamNet's drives can copy blocks to.

	.module boot

EOS_READ_BLOCK = 0xFCF3		; A device, BCDE block, HL buffer; Z = ok
EOS_DEVICE = 0xFD6F		; the device EOS booted from
PROGRAM = 0x0100

	.area	_CODE
	.area	_DATA			; (none, but the linker wants one)

	.area	_CODE
boot::
	jr	start
nblocks::
	.db	0			; patched by mkadam.py
start:
	di
	ld	sp, #0xC800
	;; A RETN where the VDP's interrupt (the Z80's NMI) goes, in case
	;; it is left on: the program turns it off, then puts its own here.
	ld	hl, #0x45ED		; RETN
	ld	(0x0066), hl
	ld	hl, #PROGRAM
	ld	de, #1
	ld	a, (nblocks)
	ld	b, a
next:
	push	bc
	push	de
	push	hl
	ld	bc, #0			; the block number's high word
	ld	a, (EOS_DEVICE)
	call	EOS_READ_BLOCK
	pop	hl
	pop	de
	pop	bc
	jr	nz, fail
	inc	h			; HL += 1024
	inc	h
	inc	h
	inc	h
	inc	de
	djnz	next
	jp	PROGRAM

	;; A block wouldn't read: turn the screen red and stop.
fail:
	ld	a, #0x06		; backdrop dark red
	out	(0xBF), a
	ld	a, #0x87		; register 7
	out	(0xBF), a
stop:
	jr	stop
