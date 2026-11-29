	;; Square waves on the Model 4's speaker (OUT 90h, bit 0), timed by
	;; counting T-states: interrupts are off while UNO runs, so nothing
	;; steals cycles from the loop.
	;;
	;;   void tone(uint16_t halves, uint16_t delay);  -- toggles the speaker
	;;   void rest(uint16_t halves, uint16_t delay);  -- same time, silent
	;;
	;; SDCC's calling convention (sdcccall 1) passes the first argument in
	;; HL and the second in DE. Each half wave takes 26 * delay + 65
	;; T-states: the inner loop is 26 a pass (dec de 6, ld a,d 4, or e 4,
	;; jr nz 12, less 5 when it falls through), and the rest of the loop
	;; 70: 34 before it (ld a,c 4, xor b 4, ld c,a 4, out 11, push de 11)
	;; and 36 after (pop de 10, dec hl 6, ld a,h 4, or l 4, jr nz 12).

	.module tone
	.area	_CODE

_tone::
	ld	b, #1
	jr	wave
_rest::
	ld	b, #0
wave:
	ld	c, #0
1$:	ld	a, c
	xor	a, b
	ld	c, a
	out	(0x90), a
	push	de
2$:	dec	de
	ld	a, d
	or	a, e
	jr	NZ, 2$
	pop	de
	dec	hl
	ld	a, h
	or	a, l
	jr	NZ, 1$
	xor	a, a
	out	(0x90), a
	ret
