/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE, 0x0102
        .equ SCORE_ROWS, 5
        .equ SCORE_FIRST, 0xff7800
        .equ SCORE_BEST, 0xff63d4
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end
score_init:
        .ifdef SCORE_CHANGER
        moveq   #9,%d0
.copy_defaults:
        move.l  %a1,(%a0)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        dbra    %d0,.copy_defaults
        bra     score_restore
        .else
        jsr     SCORE_INIT_TABLE       /* stock rows, pointers and best */
        bsr     score_restore
        jsr     0x664
        jmp     SCORE_INIT+8
        .endif

score_name_end:
        move.l  #0xd0200000,(%a1)+     /* finish the stock name display */
        move.w  %sr,-(%sp)
        movem.l %d0-%d1/%a0,-(%sp)
        lea     SCORE_FIRST+7,%a0
        moveq   #SCORE_ROWS-1,%d0
.check_players:
        /* Pending rows hold player 1..3 here. Final character offsets are
         * multiples of four, including the five native defaults. */
        move.b  (%a0),%d1
        andi.b  #3,%d1
        bne     .name_pending
        addq.l  #8,%a0
        dbra    %d0,.check_players
        bsr     score_save
.name_pending:
        movem.l (%sp)+,%d0-%d1/%a0
        move.w  (%sp)+,%ccr
        rts

score_ranges:
        .long   SCORE_FIRST             /* five displayed eight-byte rows */
        .word   SCORE_ROWS*4-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
