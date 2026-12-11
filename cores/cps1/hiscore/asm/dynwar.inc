/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,            0x0111
        .equ SCORE_ROWS,               5
        .equ SCORE_ROW_BYTES,          8
        .equ SCORE_RANK_POINTERS,      0xffe2d6
        .equ SCORE_RANK_POINTER_BYTES, 2
        .equ SCORE_FIRST,              0xffe2e2
        .equ SCORE_BEST,               0xff8158

        .globl score_init, score_name_end
score_init:
        moveq   #5,%d0
.init_row:
        move.w  %a1,(%a0)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        dbra    %d0,.init_row
        bra     score_restore

score_name_end:
        addq.b  #2,(%a3)
        /* Phase ten has claimed a row and can still change its initials. */
        cmpi.b  #10,0x156(%a5)
        beq.s   .name_done
        cmpi.b  #10,0x157(%a5)
        beq.s   .name_done
        bsr     score_save
.name_done:
        move.b  #0xc0,0x64(%a6)
        jmp     SCORE_NAME_RETURN

        .include "cores/cps1/hiscore/asm/score-rank-pointers.inc"

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
