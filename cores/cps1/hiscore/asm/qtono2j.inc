/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0117
        .equ SCORE_POINT_TABLE,   0xff50fe
        .equ SCORE_TIME_TABLE,    0xff519e
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     20
        .equ SCORE_BYTES,         2*SCORE_ROWS*SCORE_ROW_BYTES
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        jsr     0x1a218
        bsr     score_restore
        jmp     0x11ee

score_name_end:
        jsr     0x19a34
        bra     score_save

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_points
        bra     merge_time
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_points,SCORE_POINT_TABLE,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,8,4,18
        score_merge_table merge_time,SCORE_TIME_TABLE,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD+SCORE_ROWS*SCORE_ROW_WORDS,12,4,18,1

score_ranges:
        .long   SCORE_POINT_TABLE
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_TIME_TABLE
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   0
