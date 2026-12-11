/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0108
        .equ SCORE_ROWS,         10
        .equ SCORE_ROW_BYTES,    16
        .equ SCORE_FIRST,        0xfffe32
        .equ SCORE_BEST,         0xffa890
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end, score_clear_name_end
score_init:
        jsr     0x1b20                  /* native table and running best */
        bsr     score_restore
        lea     0x1b46,%a0              /* original palette source */
        jmp     0x19f2

score_name_end:
        lea     SCORE_CLASS_TABLE,%a3
        move.b  (%a3,%d0.w),(%a2)        /* final character tile */
        bra     score_save

score_clear_name_end:
        move.b  #50,(%a2)+              /* final floor and character tile */
        move.b  #36,(%a2)
        bra     score_save

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
