; UNO for the Apple III: the boot block, block 0 of the disk.
;
; The Apple III's ROM reads block 0 into A000h and jumps there, with the
; zero page register (FFD0h) at 03h and its block read routine set up.
; That routine, F479h, reads block A (high byte in X) into the page pair
; its zero page bytes 85h/86h point at, and returns with carry set if the
; read failed. This block uses it to load the program, blocks 1 to n,
; at 2000h, then jumps there. No SOS: the disk starts UNO by itself.

        .setcpu "6502"

READBLK  = $F479
BUFLO    = $85          ; the ROM's buffer pointer, in its zero page
BUFHI    = $86
BANKREG  = $FFEF        ; bank at 2000h-9FFFh
SPKR     = $C030

        .segment "BOOT"

        jmp     start
nblocks:
        .byte   0       ; blocks to load: tools/mka3.py fills it in

start:  sei
        cld
        lda     BANKREG ; bank 0 at 2000h-9FFFh
        and     #$F0
        sta     BANKREG
        lda     #0
        sta     BUFLO
        lda     #$20
        sta     BUFHI
        lda     #1
        sta     block
next:   lda     block
        ldx     #0
        jsr     READBLK
        bcc     ok
        dec     tries   ; the ROM retries too; give it 16 more
        bne     next
fail:   lda     SPKR    ; a buzz, for ever: the disk can't be read
        ldy     #0
@w:     dey
        bne     @w
        jmp     fail
ok:     lda     #16
        sta     tries
        lda     block
        cmp     nblocks
        beq     done
        inc     block
        inc     BUFHI
        inc     BUFHI
        jmp     next
done:   jmp     $2000

block:  .byte   0
tries:  .byte   16
