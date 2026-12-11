/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0104
        .equ SCORE_ROWS,         50
        .equ SCORE_FIXED_RANK,   1
        .equ SCORE_FIRST,        0xffe53a
        .equ SCORE_BEST,         0xffa4b6
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end
score_init:
        jsr     0x1112                  /* native ranking and running best */
        bsr     score_restore
        jsr     0xfdc
        jmp     0xf62

score_name_end:
        move.b  0xb2(%a0),(%a2)         /* stage reached */
        lea     3(%a2),%a2
        move.b  #1,(%a2)                /* highlight the new rank */
        bsr     score_save
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
