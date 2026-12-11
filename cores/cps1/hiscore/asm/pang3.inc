/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0118
        .equ SCORE_TOUR_TABLE,    0xff9726
        .equ SCORE_PANIC_TABLE,   0xff976c
        .equ SCORE_ROWS,          5
        .equ SCORE_ROW_BYTES,     10
        .equ SCORE_TABLE_BYTES,   SCORE_ROWS*(4+SCORE_ROW_BYTES)
        .equ SCORE_BYTES,         2*SCORE_TABLE_BYTES
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_name_end

score_init:
        lea     0x176c(%a5),%a0
        lea     0x1780(%a5),%a1
        lea     SCORE_PANIC_DEFAULTS,%a2
        jsr     SCORE_BUILD_BOARD
        bsr     score_restore

        move.w  %sr,-(%sp)
        movem.l %d0/%a0,-(%sp)
        lea     SCORE_TOUR_TABLE+SCORE_ROWS*4,%a0
        bsr     clear_badges
        lea     SCORE_PANIC_TABLE+SCORE_ROWS*4,%a0
        bsr     clear_badges
        movem.l (%sp)+,%d0/%a0
        move.w  (%sp)+,%ccr
        rts

/* The native result display clears the new-entry badge on first use. */
clear_badges:
        moveq   #SCORE_ROWS-1,%d0
.clear_row:
        bclr    #1,8(%a0)
        lea     SCORE_ROW_BYTES(%a0),%a0
        dbra    %d0,.clear_row
        rts

score_name_end:
        move.b  0x7e(%a4),-1(%a1)
        move.w  0x7c(%a4),(%a1)
        bra     score_save

score_merge:
        bsr     score_validate_record
        bne     .merge_done
        lea     SCORE_TOUR_TABLE,%a0
        move.w  #SCORE_PAYLOAD_WORD,%d7
        bsr     merge_board
        lea     SCORE_PANIC_TABLE,%a0
        move.w  #SCORE_PAYLOAD_WORD+SCORE_TABLE_BYTES/2,%d7
        bra     merge_board
.merge_done:
        rts

/* Each board starts with five long pointers into its own row pool. */
merge_board:
        lea     SCORE_ROWS*4(%a0),%a1
        lea     -SCORE_ROW_BYTES(%sp),%sp
        moveq   #(SCORE_ROWS-1)*4,%d6
.merge_row:
        move.w  %d6,%d4
        lsr.w   #1,%d4
        add.w   %d7,%d4
        addq.w  #1,%d4
        bsr     score_read_word
        move.l  %a0,%d4
        sub.w   %d4,%d0
        lsr.w   #1,%d0
        move.w  %d0,%d4
        add.w   %d7,%d4

        movea.l %sp,%a3
        moveq   #SCORE_ROW_BYTES/2-1,%d5
.read_row:
        bsr     score_read_word
        move.w  %d0,(%a3)+
        addq.w  #1,%d4
        dbra    %d5,.read_row
        bclr    #1,8(%sp)
        move.l  (%sp),%d5
        movea.l %a1,%a2
        movea.l %a0,%a6
.merge_scan:
        cmpa.l  %a1,%a6
        beq     .merge_shift
        movea.l (%a6),%a3
        cmp.l   (%a3),%d5
        bcs     .scan_next
        bhi     .merge_better

        cmpa.l  %a1,%a2
        bne     .merge_compare
        movea.l %a6,%a2
.merge_compare:
        move.l  4(%sp),%d0
        cmp.l   4(%a3),%d0
        bne     .scan_next
        move.w  8(%a3),%d0
        andi.w  #0xfdff,%d0
        cmp.w   8(%sp),%d0
        beq     .merge_next
.scan_next:
        addq.l  #4,%a6
        bra     .merge_scan
.merge_better:
        cmpa.l  %a1,%a2
        bne     .merge_shift
        movea.l %a6,%a2
.merge_shift:
        cmpa.l  %a1,%a2
        beq     .merge_next
        lea     -4(%a1),%a6
        movea.l (%a6),%a3
.shift_row:
        cmpa.l  %a2,%a6
        beq     .merge_insert
        move.l  -4(%a6),(%a6)
        subq.l  #4,%a6
        bra     .shift_row
.merge_insert:
        move.l  %a3,(%a2)
        move.l  (%sp),(%a3)+
        move.l  4(%sp),(%a3)+
        move.w  8(%sp),(%a3)
.merge_next:
        subq.w  #4,%d6
        bpl     .merge_row
        lea     SCORE_ROW_BYTES(%sp),%sp
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"

score_ranges:
        .long   SCORE_TOUR_TABLE
        .word   SCORE_BYTES/2-1
        .long   0
