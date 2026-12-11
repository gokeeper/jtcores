/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0103
        .equ SCORE_ROWS,         3
        .equ WORK_RAM_BASE,      0xff8000
        .equ SCORE_POINTERS,     0xff850c
        .equ SCORE_FIRST,        0xff8520
        .equ SCORE_BEST,         0xff80a0
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end
score_init:
        /* Initialize the ranking and row pointers before restoring scores. */
        jsr     SCORE_INIT_TABLE
        bsr     score_restore
        jsr     0x6ee
        jmp     SCORE_INIT_RETURN

score_name_end:
        move.l  %a2,4(%a1)              /* finish the native insertion */
        move.l  0x84(%a4),(%a2)+
        move.l  0x2e(%a6),(%a2)

        /* Final Fight ranks three pointers into a pool of records. Read the
         * ranked rows before copying them back in order. The canonical
         * pointers then serve both the native editor and the score merge. */
        move.w  %sr,-(%sp)
        movem.l %d0-%d5/%a0-%a1,-(%sp)
        move.b  #1,SCORE_PORT+SCORE_CONTROL
        lea     SCORE_POINTERS-WORK_RAM_BASE(%a5),%a0
        movea.l (%a0),%a1
        movem.l (%a1),%d0-%d1
        movea.l 4(%a0),%a1
        movem.l (%a1),%d2-%d3
        movea.l 8(%a0),%a1
        movem.l (%a1),%d4-%d5
        lea     SCORE_FIRST-WORK_RAM_BASE(%a5),%a1
        movem.l %d0-%d5,(%a1)
        move.l  %a1,(%a0)+
        addq.l  #8,%a1
        move.l  %a1,(%a0)+
        addq.l  #8,%a1
        move.l  %a1,(%a0)
        movem.l (%sp)+,%d0-%d5/%a0-%a1
        move.w  (%sp)+,%ccr
        bra     score_save

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*4-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
