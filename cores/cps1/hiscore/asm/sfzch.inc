/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x011f
        .equ SCORE_FIRST,         0xffaea0
        .equ SCORE_SECOND,        0xffaef0
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     16
        .equ SCORE_BOARD_BYTES,   SCORE_ROWS*SCORE_ROW_BYTES
        .equ SCORE_BYTES,         2*SCORE_BOARD_BYTES
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        jsr     0xc66e
        bsr     score_restore
        jmp     0xfa0

score_name_end:
        jsr     0x8e8e
        jsr     0x8f5a
        jsr     0x8fa4
        move.w  %sr,-(%sp)
        move.l  %a0,-(%sp)
        lea     0x400(%a6),%a0
        tst.b   0xa1(%a6)
        beq     .check_other
        lea     -0x400(%a6),%a0
.check_other:
        tst.b   0xfc(%a0)
        bgt     .name_pending
        tst.b   0xfd(%a0)
        bgt     .name_pending
        bsr     score_save
.name_pending:
        movea.l (%sp)+,%a0
        move.w  (%sp)+,%ccr
        rts

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_first
        bra     merge_second
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_first,SCORE_FIRST,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,4,4,12,0,0,0,4
        score_merge_table merge_second,SCORE_SECOND,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD+SCORE_BOARD_BYTES/2,4,4,12,0,0,0,4

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_BYTES/2-1
        .long   0
