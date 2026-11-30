	;; One screen row to the VDP, for adamhw.c's wait_vsync().
	;;
	;; void vdp_write_row(uint16_t vram, const uint8_t *src)
	;; sdcccall(1): HL = vram, DE = src. 32 bytes by OTIR, a byte every
	;; 21 T-states (5.9 us): fine in the vertical blank or with the
	;; display off, too fast while the VDP is drawing the picture.

	.module vdp

	.area	_CODE

_vdp_write_row::
	ld	a, l
	out	(0xBF), a
	ld	a, h
	or	a, #0x40		; write
	out	(0xBF), a
	ex	de, hl
	ld	bc, #0x20BE		; B = 32 bytes, C = the data port
	otir
	ret
