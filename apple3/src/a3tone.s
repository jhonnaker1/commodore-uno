; UNO for the Apple III: the speaker. Each touch of C030h flips it.
        .setcpu "6502"
        .export _a3_tone, _a3_square
        .import popa, popax
        .importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2

; void __fastcall__ a3_tone(unsigned char delay, unsigned int count)
; Clicks COUNT times (A/X), DELAY loops of 5 cycles apart.
_a3_tone:
        sta     tmp2            ; count, low
        stx     tmp3            ; count, high
        jsr     popa
        sta     tmp1            ; delay
@click: lda     $C030
        ldx     tmp1
@wait:  dex
        bne     @wait
        lda     tmp2
        bne     @lo
        lda     tmp3
        beq     @done
        dec     tmp3
@lo:    dec     tmp2
        lda     tmp2
        ora     tmp3
        bne     @click
@done:  rts

; void __fastcall__ a3_square(unsigned int half, unsigned int clicks)
; A square wave: CLICKS flips of the speaker (A/X), each HALF loops of
; 20 cycles (and some 45 more) after the last. HALF must be at least 1.
; With interrupts off the timing is the loop's own: a3sound.c's table
; turns pitches into HALF for the 1.5 MHz the 6502 runs at with the
; screen on.
_a3_square:
        sta     ptr2            ; clicks
        stx     ptr2+1
        jsr     popax
        sta     ptr1            ; half
        stx     ptr1+1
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
        rts
