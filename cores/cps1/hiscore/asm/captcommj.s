/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE, 0x0101
        .equ SCORE_ROWS, 50
        .equ SCORE_FIRST, 0xff0000
        .equ SCORE_BEST, 0xffa8c2
        .equ SCORE_VALUE_OFFSET, 4

        .globl score_init, score_name_end, score_name_timeout
score_init:
        jsr     0xeae                   /* stock table and running best */
        bsr     score_restore
        jsr     0xf80
        jmp     0xe8e

score_name_end:
        subq.b  #1,0x124e(%a5)          /* editors remaining */
        bne     .manual_pending
        bsr     score_save
        jmp     0xe1c2
.manual_pending:
        jmp     0xe20a

score_name_timeout:
        subq.b  #1,0x124e(%a5)
        bne     .timeout_pending
        bsr     score_save
        jmp     0xe22c
.timeout_pending:
        jmp     0xe236

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*4-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
