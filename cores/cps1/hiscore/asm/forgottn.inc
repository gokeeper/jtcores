/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0119
        .equ SCORE_FIRST,         0xffe142
        .equ SCORE_ROWS,          5
        .equ SCORE_BEST,          0xffb2a0
        .equ SCORE_VALUE_OFFSET,  0

        .global score_init, score_name_end

score_init:
        moveq   #9,%d0
.copy_defaults:
        move.w  %a1,(%a0)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        dbra    %d0,.copy_defaults
        bra     score_restore

score_name_end:
        addq.l  #2,%a2
        movea.w (%a2),%a3
        move.l  %d0,(%a3)+
        move.l  (%a1),(%a3)
        bra     score_save

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
