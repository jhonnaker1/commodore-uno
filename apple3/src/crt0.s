; UNO for the Apple III: start up, at 2000h, where the boot block loads
; the program and jumps.
;
; The header's size and sum are filled in by tools/mka3.py; m1 checks
; the sum, to show the whole program came in.

        .setcpu "6502"
        .export __STARTUP__ : absolute = 1
        .export _a3_header
        .import _main, zerobss
        .import __STACKTOP__
        .importzp sp

        .segment "STARTUP"

_a3_header:
        jmp     start
        .word   0               ; bytes in the program, from 2000h
        .word   0               ; their sum, mod 65536, past these 7 bytes

start:  sei
        cld
        ldx     #$FF
        txs
        ; The zero page is at 0300h (the ROM's). The 6502's (zp),y also
        ; reads a byte in page 0300h^0C00h = 0F00h: bit 7 set there sends
        ; the access to another bank. Keep that page clear.
        lda     #0
        tax
@clr:   sta     $0F00,x
        inx
        bne     @clr
        lda     #<__STACKTOP__
        sta     sp
        lda     #>__STACKTOP__
        sta     sp+1
        jsr     zerobss
        jsr     _main
@hang:  jmp     @hang
