/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0106
        .equ SCORE_ROWS,         50
        .equ SCORE_ROW_BYTES,    16
        .equ SCORE_SIGNED_RANK,  1     /* match the native sort of the default rows */
        .equ SCORE_FIRST,        0xfff03e
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end
score_init:
        jsr     SCORE_INIT_ROUTINE
        bsr     score_restore
        jmp     0xa6a4

score_name_end:
        move.b  0x4d9(%a5),%d0         /* stage number stored in the native row */
        addq.b  #1,%d0
        move.b  %d0,(%a0)+
        jsr     SCORE_SORT_ROUTINE
        bsr     score_save
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
