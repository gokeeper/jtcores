/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0115
        .equ SCORE_TIME_TABLE,    0xffeed0
        .equ SCORE_POINT_TABLE,   0xffef10
        .equ SCORE_ROWS,          5
        .equ SCORE_BYTES,         SCORE_ROWS*8*2
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        jsr     SCORE_POINT_DEFAULTS
        jsr     SCORE_TIME_DEFAULTS
        bsr     score_restore
        jmp     SCORE_INIT_RETURN

/* The completed name is used for both rankings. Commit after both native
 * insertion routines have run. */
score_name_end:
        jsr     SCORE_INSERT_TIME
        jsr     SCORE_INSERT_POINTS
        bra     score_save

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_time
        bra     merge_points
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_time,SCORE_TIME_TABLE,SCORE_ROWS,8,SCORE_PAYLOAD_WORD,0,4,8,1,0,SCORE_TIME_HIGHLIGHT
        score_merge_table merge_points,SCORE_POINT_TABLE,SCORE_ROWS,8,SCORE_PAYLOAD_WORD+SCORE_ROWS*4,0,4,8,0,0,SCORE_POINT_HIGHLIGHT

score_ranges:
        .long   SCORE_TIME_TABLE
        .word   SCORE_ROWS*4-1
        .long   SCORE_POINT_TABLE
        .word   SCORE_ROWS*4-1
        .long   0
