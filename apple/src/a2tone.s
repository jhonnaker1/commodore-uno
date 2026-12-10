; UNO for the Apple //e: the speaker. Each touch of C030h flips it.
; (A read in C, even a volatile one, is dropped by cc65 when its value
; goes nowhere, so the speaker is touched here, in a timed loop.)
        .setcpu "6502"
        .export _a2_square
        .import popax
        .importzp tmp1, tmp2, ptr1, ptr2

; void __fastcall__ a2_square(unsigned int half, unsigned int clicks)
; A square wave: CLICKS flips of the speaker (A/X), each HALF loops of
; 20 cycles (and some 36 more) after the last. HALF must be at least 1.
; Interrupts are held off while it plays, so the timing is the loop's
; own: applesound.c's table turns pitches into HALF for the //e's
; 1.0205 MHz.
_a2_square:
        sta     ptr2            ; clicks
        stx     ptr2+1
        jsr     popax
        sta     ptr1            ; half
        stx     ptr1+1
        php
        sei
@click: lda     $C030           ; 4
        lda     ptr1            ; 3  the delay, counted down in tmp1/tmp2
        sta     tmp1            ; 3
        lda     ptr1+1          ; 3
        sta     tmp2            ; 3
@d:     lda     tmp1            ; 3
        bne     @n              ; 3 (2 + 5 when the low byte wraps)
        dec     tmp2
@n:     dec     tmp1            ; 5
        lda     tmp1            ; 3
        ora     tmp2            ; 3
        bne     @d              ; 3   = 20 a loop
        lda     ptr2            ; the clicks left
        bne     @l
        dec     ptr2+1
@l:     dec     ptr2
        lda     ptr2
        ora     ptr2+1
        bne     @click
        plp
        rts
