/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_CUSTOM_MERGE, 1
        .ifndef SCORE_RANK_POINTER_BYTES
        .equ SCORE_RANK_POINTER_BYTES, 4
        .endif

/* Reconcile through the native pointer list. As with a native insertion,
 * reuse the last row's storage for a qualifying entry and move pointers. */
score_merge:
        bsr     score_validate_record
        bne     .merge_done
        lea     SCORE_RANK_POINTERS,%a0
        lea     SCORE_ROWS*SCORE_RANK_POINTER_BYTES(%a0),%a1
        move.w  #SCORE_PAYLOAD_WORD+(SCORE_ROWS-1)*SCORE_ROW_WORDS,%d4
        moveq   #SCORE_ROWS-1,%d7
.merge_rank:
        bsr     score_read_long
        move.l  %d0,%d6
        bsr     score_read_long
        .ifdef SCORE_RANK_LOW_WORD_MASK
        andi.l  #(0xffff0000+SCORE_RANK_LOW_WORD_MASK),%d0
        .endif
        move.l  %d0,%d5
        movea.l %a0,%a2
        movea.l %a1,%a6
.merge_scan:
        cmpa.l  %a1,%a2
        beq     .merge_shift
        .if SCORE_RANK_POINTER_BYTES == 2
        movea.w (%a2),%a3
        .else
        movea.l (%a2),%a3
        .endif
        cmp.l   (%a3),%d6
        bcs     .merge_advance
        cmpa.l  %a1,%a6
        bne     .merge_compare
        movea.l %a2,%a6
.merge_compare:
        cmp.l   (%a3),%d6
        bhi     .merge_shift
        move.l  4(%a3),%d0
        .ifdef SCORE_RANK_LOW_WORD_MASK
        andi.l  #(0xffff0000+SCORE_RANK_LOW_WORD_MASK),%d0
        .endif
        cmp.l   %d5,%d0
        beq     .merge_next
.merge_advance:
        addq.l  #SCORE_RANK_POINTER_BYTES,%a2
        bra     .merge_scan
.merge_shift:
        cmpa.l  %a1,%a6
        beq     .merge_next
        lea     -SCORE_RANK_POINTER_BYTES(%a1),%a2
        .if SCORE_RANK_POINTER_BYTES == 2
        movea.w (%a2),%a3
        .else
        movea.l (%a2),%a3
        .endif
.merge_shift_slot:
        cmpa.l  %a6,%a2
        beq     .merge_insert
        .if SCORE_RANK_POINTER_BYTES == 2
        move.w  -2(%a2),(%a2)
        .else
        move.l  -4(%a2),(%a2)
        .endif
        subq.l  #SCORE_RANK_POINTER_BYTES,%a2
        bra     .merge_shift_slot
.merge_insert:
        .if SCORE_RANK_POINTER_BYTES == 2
        move.w  %a3,(%a6)
        .else
        move.l  %a3,(%a6)
        .endif
        move.l  %d6,(%a3)
        move.l  %d5,4(%a3)
.merge_next:
        subq.w  #SCORE_ROW_BYTES,%d4
        dbra    %d7,.merge_rank
        move.w  #SCORE_PAYLOAD_WORD+SCORE_ROWS*SCORE_ROW_WORDS,%d4
        bsr     score_read_long
        cmp.l   SCORE_BEST,%d0
        bls     .merge_done
        move.l  %d0,SCORE_BEST
.merge_done:
        rts
