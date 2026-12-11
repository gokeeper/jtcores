/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_ROWS,          11
        .equ SCORE_BOARD_BYTES,   SCORE_ROWS*8
        .equ SCORE_BYTES,         2*SCORE_BOARD_BYTES
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        moveq   #SCORE_BOARD_BYTES,%d0
.copy_defaults:
        move.b  (%a0)+,(%a1)+
        subq.b  #1,%d0
        bne     .copy_defaults
        bra     score_restore

score_name_end:
        move.w  (%a0)+,(%a1)+
        move.b  (%a0)+,(%a1)+
        move.b  0xf0(%a6),(%a1)+
        bra     score_save

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_single
        bra     merge_team
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_single,SCORE_FIRST,SCORE_ROWS,8,SCORE_PAYLOAD_WORD,0,4,8
        score_merge_table merge_team,SCORE_FIRST+SCORE_BOARD_BYTES,SCORE_ROWS,8,SCORE_PAYLOAD_WORD+SCORE_BOARD_BYTES/2,0,4,8

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_BYTES/2-1
        .long   0
