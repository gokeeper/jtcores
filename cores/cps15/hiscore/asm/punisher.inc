/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,       0x0107
        .equ SCORE_ROWS,          50
        .equ SCORE_ROW_BYTES,     8
        .equ SCORE_RANK_POINTERS, 0xff7896
        .equ SCORE_RANK_LOW_WORD_MASK, 0xff7f
        .equ SCORE_FIRST,         0xff795e
        .equ SCORE_BEST,          0xff5b92

        .globl score_init, score_name_end
score_init:
        jsr     0x6936                  /* native ranking and running best */
        bsr     score_restore
        jsr     0xc3a
        jmp     0x683a

score_name_end:
        move.l  %a3,(%a1)              /* publish the native row pointer */
        move.w  #180,0x92(%a4)
        bsr     score_save
        jmp     0x12e92

        .include "cores/cps1/hiscore/asm/score-rank-pointers.inc"

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
