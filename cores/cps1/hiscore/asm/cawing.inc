/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,       0x010e
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     8
        .equ SCORE_RANK_POINTERS, 0xffda04
        .equ SCORE_FIRST,         0xffd9b4
        .equ SCORE_BEST,          0xffda2c

        .globl score_init, score_name_end
score_init:
        move.l  (%a1),SCORE_BEST
        moveq   #5,%d6
.init_row:
        move.l  (%a1)+,(%a0)+
        move.l  (%a1)+,(%a0)+
        dbra    %d6,.init_row
        bsr     score_restore
        jmp     SCORE_INIT_RETURN

score_name_end:
        addq.b  #2,0x82(%a6)
        clr.b   0x83(%a6)
        clr.b   0x84(%a6)
        /* Wait for the other player if their initials are still being edited. */
        cmpi.w  #0x0802,0x0382(%a5)
        beq.s   .name_done
        cmpi.w  #0x0802,0x0482(%a5)
        beq.s   .name_done
        bsr     score_save
.name_done:
        clr.b   0x85(%a6)
        rts

        .include "cores/cps1/hiscore/asm/score-rank-pointers.inc"

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
