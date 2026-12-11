/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0120
        .equ SCORE_WANDERERS,     0xffd0f6
        .equ SCORE_CHARIOT,       0xffd1be
        .equ SCORE_DONT_PULL,     0xffd286
        .equ SCORE_BEST,          0xff0dae
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     16
        .equ SCORE_BOARD_BYTES,   SCORE_ROWS*SCORE_ROW_BYTES
        .equ SCORE_BYTES,         3*SCORE_BOARD_BYTES+12
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init

score_init:
        move.l  (%a2),-0x7252(%a5)
        move.w  #4,%d0
.copy_defaults:
        move.l  %a1,(%a0)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        move.l  (%a2)+,(%a1)+
        dbra    %d0,.copy_defaults
        bra     score_restore

/* The renderer also runs when the editor opens. The native flag becomes
 * nonzero on submission, after the game has finished inserting the row. */
        .macro score_results label, flag, resume
        .global \label
\label:
        move.w  %sr,-(%sp)
        tst.b   \flag(%a6)
        beq     .Ldraw\@
        bsr     score_save
.Ldraw\@:
        move.w  (%sp)+,%ccr
        movea.l #0x90a070,%a0
        jmp     \resume
        .endm
        score_results score_wanderers_end,0x73,SCORE_WANDERERS_RETURN
        .ifdef SCORE_CHARIOT_RETURN
        score_results score_chariot_end,0x73,SCORE_CHARIOT_RETURN
        .endif
        score_results score_dont_pull_end,0x53,SCORE_DONT_PULL_RETURN

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        bsr     merge_wanderers
        bsr     merge_chariot
        bsr     merge_dont_pull
        move.w  #SCORE_PAYLOAD_WORD+3*SCORE_BOARD_BYTES/2,%d4
        lea     SCORE_BEST,%a0
        moveq   #2,%d7
.merge_best:
        bsr     score_read_long
        cmp.l   (%a0),%d0
        bls     .best_next
        move.l  %d0,(%a0)
.best_next:
        addq.l  #4,%a0
        dbra    %d7,.merge_best
.merge_done:
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_wanderers,SCORE_WANDERERS,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,0,4,16
        score_merge_table merge_chariot,SCORE_CHARIOT,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD+SCORE_BOARD_BYTES/2,0,4,16
        score_merge_table merge_dont_pull,SCORE_DONT_PULL,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD+SCORE_BOARD_BYTES,0,4,16

score_ranges:
        .long   SCORE_WANDERERS
        .word   SCORE_BOARD_BYTES/2-1
        .long   SCORE_CHARIOT
        .word   SCORE_BOARD_BYTES/2-1
        .long   SCORE_DONT_PULL
        .word   SCORE_BOARD_BYTES/2-1
        .long   SCORE_BEST
        .word   5
        .long   0
