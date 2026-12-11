/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0110
        .equ SCORE_ROWS,         10
        .equ SCORE_FIRST,        0xff89d2
        .equ SCORE_BEST,         0xff0ca4
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end, score_name_pad
score_init:
        moveq   #9,%d0
.init_row:
        move.l  %a1,(%a0)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        dbra    %d0,.init_row
        bra     score_restore

score_name_end:
        move.b  #32,(%a2)
        move.b  #32,(%a3)
        bsr     score_save
        jmp     SCORE_NAME_RETURN

score_name_pad:
        addq.w  #1,%d3
.pad_initials:
        move.b  #32,(%a2)+
        move.b  #32,(%a3)+
        dbra    %d3,.pad_initials
        bsr     score_save
        jmp     SCORE_PAD_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
