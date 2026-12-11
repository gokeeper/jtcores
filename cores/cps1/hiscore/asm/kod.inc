/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,      0x0105
        .equ SCORE_ROWS,         5
        .equ SCORE_FIRST,        0xffff9d94
        .equ SCORE_VALUE_OFFSET, 0

        .globl score_init, score_name_end
score_init:
        jsr     SCORE_INIT_ROUTINE
        bsr     score_restore
        jmp     SCORE_INIT_RETURN

score_name_end:
        andi.b  #15,7(%a2)              /* finish the native character field */
        move.w  %sr,-(%sp)
        /* A later finisher can be displaced into one of the two spare
         * rows while the other players are still entering their names. */
        cmpa.l  #SCORE_FIRST+SCORE_ROWS*SCORE_ROW_BYTES,%a2
        bcc.s   .name_done
        bsr     score_save
.name_done:
        move.w  (%sp)+,%ccr
        jmp     SCORE_NAME_RETURN

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*SCORE_ROW_WORDS-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
