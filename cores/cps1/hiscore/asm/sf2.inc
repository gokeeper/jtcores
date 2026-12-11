/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_ROWS,          5
        .equ SCORE_VALUE_OFFSET,  0

        .global score_init, score_name_end

score_init:
        moveq   #5,%d6
.copy_defaults:
        move.l  (%a1)+,(%a0)+
        move.l  (%a1)+,(%a0)+
        dbra    %d6,.copy_defaults
        bsr     score_restore
        jmp     SCORE_BOOT_RETURN

score_name_end:
        suba.l  #8,%a1
        dbra    %d6,.sort_more
        bra     score_save
.sort_more:
        jmp     SCORE_SORT_LOOP

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
