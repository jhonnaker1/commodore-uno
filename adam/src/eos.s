	;; The keyboard, through EOS, which the ADAM's keyboard is reached by:
	;; it is a device on AdamNet, not a port the Z80 can read. EOS's
	;; START/END READ KEYBOARD (jump table at FC30h, per the EOS
	;; Programmer's Manual; the code behind them checked in a disassembly
	;; of EOS in RAM) ask for a key and then poll for the answer, so the
	;; program never waits on the keyboard.
	;;
	;; SDCC's sdcccall(1): an 8 bit result in A, a 16 bit one in DE.
	;; EOS uses IY and maybe IX, which SDCC expects kept.

	.module eos

EOS_START_READ_KEYBOARD = 0xFCA8	; Z = asked; else A = error
EOS_END_READ_KEYBOARD = 0xFC4B		; NC = not yet; C: Z = A key, else A error

	.area	_CODE

	;; uint8_t eos_kbd_start(void): 0, or EOS's error code.
_eos_kbd_start::
	push	ix
	push	iy
	call	EOS_START_READ_KEYBOARD
	pop	iy
	pop	ix
	ret	nz
	xor	a, a
	ret

	;; uint16_t eos_kbd_end(void): 0x01xx no answer yet; 0x00kk key kk;
	;; 0x02ee error ee (ask again with eos_kbd_start()).
_eos_kbd_end::
	push	ix
	push	iy
	call	EOS_END_READ_KEYBOARD
	pop	iy
	pop	ix
	ld	e, a
	ld	d, #1
	ret	nc
	ld	d, #0
	ret	z
	ld	d, #2
	ret
