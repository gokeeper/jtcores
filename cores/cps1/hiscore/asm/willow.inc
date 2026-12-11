/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x010f
        .equ SCORE_ROWS,         10
        .equ SCORE_FIRST,        0xffefc6
        .equ SCORE_BEST,         0xfff03e
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end, score_name_timeout
score_init:
        move.l  (%a1),SCORE_BEST
        moveq   #9,%d6
.init_row:
        move.l  (%a1)+,(%a0)+
        move.l  (%a1)+,(%a0)+
        dbra    %d6,.init_row
        bsr     score_restore
        jmp     0x1490

score_name_end:
        addq.w  #2,4(%a5)
        clr.w   8(%a5)
        clr.w   0x1c(%a6)
        bsr     score_save
        jmp     SCORE_NAME_RETURN

score_name_timeout:
        clr.w   8(%a5)
        movea.l 0x10(%a6),%a1
        move.w  #9,2(%a1)
        bsr     score_save
        jmp     SCORE_TIMEOUT_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
