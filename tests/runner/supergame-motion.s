; SPDX-License-Identifier: MIT
        processor 6502

; SuperGame+RAM mapping: A7800-CARTRIDGES-AND-PERIPHERALS §2.1.
; The last bank is fixed at $C000 and $4000 is cartridge RAM.
        ORG $00000
        ds $1C000, 0
        RORG $C000

INPTCTRL = $01
BACKGRND = $20
P0C3     = $23
MSTAT    = $28
DPPH     = $2C
DPPL     = $30
CTRL     = $3C
SWCHA    = $0280
SWACNT   = $0281
POSITION = $4000
OBJECT   = $1800

reset
        sei
        cld
        ldx #$FF
        txs
        lda #$07
        sta INPTCTRL
        lda #$60
        sta CTRL
        lda #0
        sta SWACNT
        sta BACKGRND
        lda #$0F
        sta P0C3
        lda #32
        sta POSITION

        ; Direct 160A object, one byte wide, followed by a terminator.
        ; A7800-MARIA §§2–3 describe the header and line offsets.
        lda #<pixels
        sta OBJECT
        lda #$1F
        sta OBJECT+1
        lda #>pixels
        sta OBJECT+2
        lda #0
        sta OBJECT+4
        sta OBJECT+5
        sta OBJECT+6
        sta OBJECT+7
        lda #>zones
        sta DPPH
        lda #<zones
        sta DPPL

        ; SWCHA bit 7 goes low on P1 Right (A7800-CARTRIDGES-AND-PERIPHERALS §3.1).
        ; Latch the destination in cartridge RAM until a fresh boot.
visible
        bit MSTAT
        bmi visible
vblank
        bit MSTAT
        bpl vblank
        lda SWCHA
        bmi draw
        lda #96
        sta POSITION
draw
        lda POSITION
        sta OBJECT+3
        lda #$40
        sta CTRL
        jmp visible

halt
        rti
blank
        .byte 0, 0, 0, 0
zones
        REPEAT 5
        .byte 15, >blank, <blank
        REPEND
        .byte 7, >OBJECT, <OBJECT
        REPEAT 10
        .byte 15, >blank, <blank
        REPEND

        ds $F800-*, $FF
pixels
        REPEAT 7
        .byte $FF
        ds 255, 0
        REPEND
        .byte $FF
        ds $FFF8-*, 0
        ; The signature flags and vectors mirror the owned diagnostics.
        .byte $FF, $C7
        .word halt, reset, halt
