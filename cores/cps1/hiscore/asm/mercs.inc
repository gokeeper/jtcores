/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,       0x010b
        .equ SCORE_ROWS,          10
        .equ SCORE_ROW_BYTES,     16
        .equ SCORE_FIRST,         0xff0fd0
        .equ SCORE_BEST,          0xffff0f70
        .equ SCORE_VALUE_OFFSET,  0
        .equ SCORE_UNPACKED_BCD,  1

        .globl score_init, score_name_end
score_init:
        move.l  (%a0),SCORE_BEST         /* default best from the ROM table */
        move.l  4(%a0),SCORE_BEST+4
        bsr     score_restore
        jmp     0x113e

score_name_end:
        move.b  #0x88,-0x6f90(%a5)
        bsr     score_save
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   SCORE_BEST_BYTES/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
