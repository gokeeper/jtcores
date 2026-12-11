/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0113
        .equ SCORE_FIRST,         0xff0f68
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     32
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        move.w  #79,%d7
.copy_defaults:
        move.w  (%a0)+,(%a1)+
        dbra    %d7,.copy_defaults
        bra     score_restore

score_name_end:
        move.b  0xc0(%a6),(%a0)+
        move.b  0xc1(%a6),(%a0)+
        move.b  0xc2(%a6),(%a0)+
        bra     score_save

score_merge:
        bsr     score_validate_record
        beq     merge_rankings
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_rankings,SCORE_FIRST,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,0,8,23

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_BYTES/2-1
        .long   0
