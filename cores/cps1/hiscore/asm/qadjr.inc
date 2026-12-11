/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0122
        .equ SCORE_FIRST,         0xff4ba8
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     20
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        jsr     0x5e636
        bsr     score_restore
        /* The last word requests a portrait animation for a new entry. */
        move.w  %sr,-(%sp)
        movem.l %d2/%a2,-(%sp)
        jsr     0x5e624
        movem.l (%sp)+,%d2/%a2
        move.w  (%sp)+,%ccr
        jmp     0xee0

score_name_end:
        lea     -13300(%a5),%a1
        lea     -13320(%a5),%a2
        jsr     0x5e7b6
        bra     score_save

score_merge:
        bsr     score_validate_record
        beq     merge_rankings
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_rankings,SCORE_FIRST,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,8,4,18,0,2

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_BYTES/2-1
        .long   0
