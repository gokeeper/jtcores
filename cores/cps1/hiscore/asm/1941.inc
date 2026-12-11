/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0109
        .equ SCORE_ROWS,         5
        .equ SCORE_FIRST,        0xff96a8
        .equ SCORE_BEST,         0xff0d98
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end
score_init:
        moveq   #9,%d0
.init_row:
        move.l  %a1,(%a0)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        dbra    %d0,.init_row
        bra     score_restore

score_name_end:
        sub.b   %d0,%d2
.shift_row:
        move.l  -(%a0),-(%a3)
        move.l  -(%a0),-(%a3)
        dbra    %d2,.shift_row
        move.l  (%a1)+,(%a2)+
        move.l  (%a1)+,(%a2)+
        bsr     score_save
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
