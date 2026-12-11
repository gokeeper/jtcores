/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,       0x010a
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     16
        .equ SCORE_FIRST,         0xffff101c
        .equ SCORE_BEST,          0xffff107c
        .equ SCORE_VALUE_OFFSET,  0
        .equ SCORE_UNPACKED_BCD,  1

        .globl score_init, score_name_end
score_init:
        move.l  -80(%a0),SCORE_BEST     /* default best is the first ROM row */
        move.l  -76(%a0),SCORE_BEST+4
        bra     score_restore

score_name_end:
        move.l  (%a3)+,(%a2)+
        move.l  (%a3)+,(%a2)+
        move.l  (%a3)+,(%a2)+
        move.l  (%a3)+,(%a2)+
        /* A second player may drop into the spare row during name entry. */
        cmpa.l  #SCORE_FIRST+SCORE_ROWS*SCORE_ROW_BYTES,%a2
        bhi.s   .name_done
        bsr     score_save
.name_done:
        addq.w  #1,%d7
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   SCORE_BEST_BYTES/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
