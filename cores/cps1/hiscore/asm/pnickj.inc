/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0114
        .equ SCORE_STAGE_TABLE,   0xff2574
        .equ SCORE_POINT_TABLE,   0xff259e
        .equ SCORE_BEST,          0xff8534
        .equ SCORE_ROWS,          5
        .equ SCORE_BYTES,         SCORE_ROWS*(8+16)+4
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        jsr     0x110f8
        jsr     0x11650
        move.l  #0x00012000,0x534(%a5)
        bsr     score_restore
        move.w  %sr,-(%sp)
        move.l  %a0,-(%sp)
        lea     SCORE_POINT_TABLE,%a0
        .rept SCORE_ROWS
        clr.l   12(%a0)
        lea     16(%a0),%a0
        .endr
        movea.l (%sp)+,%a0
        move.w  (%sp)+,%ccr
        jmp     0x403a

score_name_end:
        jsr     0x11686
        bsr     score_save
        jmp     0x7c4e

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_stage
        bsr     merge_points
        move.w  #SCORE_PAYLOAD_WORD+(SCORE_BYTES-4)/2,%d4
        bsr     score_read_long
        cmp.l   SCORE_BEST,%d0
        bls     .merge_done
        move.l  %d0,SCORE_BEST
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_stage,SCORE_STAGE_TABLE,SCORE_ROWS,8,SCORE_PAYLOAD_WORD,3,1,8
        score_merge_table merge_points,SCORE_POINT_TABLE,SCORE_ROWS,16,SCORE_PAYLOAD_WORD+SCORE_ROWS*4,4,4,12,0,1

score_ranges:
        .long   SCORE_STAGE_TABLE
        .word   SCORE_ROWS*4-1
        .long   SCORE_POINT_TABLE
        .word   SCORE_ROWS*8-1
        .long   SCORE_BEST
        .word   1
        .long   0
