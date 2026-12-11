/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0121
        .equ SCORE_FIRST,         0xffe96e
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     12
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        jsr     0x13266
        bsr     score_restore
        jmp     0x2e32

score_name_end:
        jsr     0x768a
        addq.l  #8,%sp
        move.w  %sr,-(%sp)
        move.l  %d0,-(%sp)
        move.l  %a0,-(%sp)
        moveq   #1,%d0
        eor.w   %d3,%d0
        add.w   %d0,%d0
        lea     0xffe22c,%a0
        cmpi.w  #7,(%a0,%d0.w)
        bne     .commit
        lea     0xffe23c,%a0
        tst.w   (%a0,%d0.w)
        beq     .commit
        cmpi.w  #0x100,(%a0,%d0.w)
        beq     .commit
        lsr.w   #1,%d0
        lea     0xffe93a,%a0
        cmpi.b  #5,(%a0,%d0.w)
        bcs     .name_pending
.commit:
        bsr     score_save
.name_pending:
        movea.l (%sp)+,%a0
        move.l  (%sp)+,%d0
        move.w  (%sp)+,%ccr
        jmp     0x10c7c

score_merge:
        bsr     score_validate_record
        beq     merge_rankings
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"
        .include "cores/cps1/hiscore/asm/score-merge-table.inc"
        score_merge_table merge_rankings,SCORE_FIRST,SCORE_ROWS,SCORE_ROW_BYTES,SCORE_PAYLOAD_WORD,8,4,12,0,0,0,0,6

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_BYTES/2-1
        .long   0
