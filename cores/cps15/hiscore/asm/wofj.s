/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE, 0x0102
        .equ SCORE_BYTES, 44

        .globl score_init, score_name_end
score_init:
        jsr     0x686e                  /* stock rows, pointers and best */
        bsr     score_restore
        jsr     0x664
        jmp     0x679a

score_name_end:
        jsr     0xcaa2                  /* finalize the name and character */
        move.b  #4,0x29(%a6)
        move.w  %sr,-(%sp)
        movem.l %d0-%d1/%a0,-(%sp)
        lea     0xff7807,%a0
        moveq   #4,%d0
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
        jmp     0xc982

score_ranges:
        .long   0xff7800                /* five displayed eight-byte rows */
        .word   40/2-1
        .long   0xff63d4                /* independent running best */
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
