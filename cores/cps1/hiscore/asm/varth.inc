/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,       0x010d
        .equ SCORE_ROWS,          10
        .equ SCORE_FIRST,         0xfff9ea
        .equ SCORE_BEST,          0xfffa42
        .equ SCORE_VALUE_OFFSET,  0

        .globl score_init, score_service_init, score_name_end
score_init:
        bsr     score_init_rows
        jmp     0x86e

score_service_init:
        bsr     score_init_rows
        jmp     0x8026a

score_init_rows:
        move.l  (%a1),SCORE_BEST
        moveq   #9,%d6
.init_row:
        move.l  (%a1)+,(%a0)+
        move.l  (%a1)+,(%a0)+
        dbra    %d6,.init_row
        bra     score_restore

score_name_end:
        addq.b  #2,0x82(%a6)
        clr.b   0x83(%a6)
        clr.b   0x84(%a6)
        /* Wait for the other player if they claimed a row before entry. */
        cmpi.b  #8,0x0382(%a5)
        bne.s   .check_player_two
        tst.b   0x0383(%a5)
        bne.s   .name_done
.check_player_two:
        cmpi.b  #8,0x0482(%a5)
        bne.s   .save_scores
        tst.b   0x0483(%a5)
        bne.s   .name_done
.save_scores:
        bsr     score_save
.name_done:
        clr.b   0x85(%a6)
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
