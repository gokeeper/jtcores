/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x011c
        .equ SCORE_FIRST,         0xff85ea
        .equ SCORE_SECOND,        0xff864a
        .equ SCORE_BEST,          0xffc762
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     16
        .equ SCORE_BOARD_BYTES,   SCORE_ROWS*SCORE_ROW_BYTES
        .equ SCORE_BYTES,         2*SCORE_BOARD_BYTES+4
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        move.l  #0,0x4ae(%a5)
        bsr     score_restore
        jmp     0x1514

score_name_end:
        addq.w  #1,%d2
        lea     16(%a1),%a1
        bra     score_save

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_first
        bsr     merge_second
        move.w  #SCORE_PAYLOAD_WORD+(SCORE_BYTES-4)/2,%d4
        bsr     score_read_long
        cmp.l   SCORE_BEST,%d0
        bls     .merge_done
        move.l  %d0,SCORE_BEST
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_first,SCORE_FIRST,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,0,4,11
        score_merge_table merge_second,SCORE_SECOND,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD+SCORE_BOARD_BYTES/2,0,4,11

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_BOARD_BYTES/2-1
        .long   SCORE_SECOND
        .word   SCORE_BOARD_BYTES/2-1
        .long   SCORE_BEST
        .word   1
        .long   0
