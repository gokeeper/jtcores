/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PROFILE,       0x0116
        .equ SCORE_NAME_POOL,     0xffbf4c
        .equ SCORE_NAME_PTRS,     0xffbf7c
        .equ SCORE_VALUE_PTRS,    0xffbfac
        .equ SCORE_PTR_DELTA,     SCORE_NAME_PTRS-SCORE_VALUE_PTRS
        .equ SCORE_BEST,          0xff087a
        .equ SCORE_BYTES,         124
        .equ SCORE_CUSTOM_MERGE,  1

        .global score_init, score_results_end

score_init:
        moveq   #5,%d0
.copy_defaults:
        move.l  (%a2)+,(%a0)+
        move.l  (%a2)+,(%a0)+
        move.l  (%a3)+,(%a1)+
        dbra    %d0,.copy_defaults
        bsr     score_restore
        jmp     SCORE_INIT_RETURN

/* The game blinks the newly submitted rank on the results screen.
 * Reconcile once the screen closes, when its row can safely move. */
score_results_end:
        subq.w  #1,0x362e(%a5)
        beq     .results_expired
        jmp     SCORE_RESULTS_RETURN
.results_expired:
        bsr     score_save
        jmp     SCORE_RESULTS_EXIT

/* The game ranks five pairs of name and score pointers. The sixth pair
 * is allocated at startup and does not participate in ranking. */
score_merge:
        bsr     score_validate_record
        bne     .merge_done
        moveq   #16,%d7
.merge_row:
        move.w  %d7,%d4
        lsr.w   #1,%d4
        addi.w  #SCORE_PAYLOAD_WORD+(SCORE_VALUE_PTRS-SCORE_NAME_POOL)/2+1,%d4
        bsr     score_read_word
        bsr     score_pool_word
        bsr     score_read_long
        move.l  %d0,%d6

        move.w  %d7,%d4
        lsr.w   #1,%d4
        addi.w  #SCORE_PAYLOAD_WORD+(SCORE_NAME_PTRS-SCORE_NAME_POOL)/2+1,%d4
        bsr     score_read_word
        bsr     score_pool_word
        bsr     score_read_long
        move.l  %d0,%d5
        bsr     score_read_long
        move.l  %d0,%d2

        lea     SCORE_VALUE_PTRS,%a0
        lea     20(%a0),%a1
        movea.l %a1,%a2
.merge_scan:
        cmpa.l  %a1,%a0
        beq     .merge_shift
        movea.l (%a0),%a3
        cmp.l   (%a3),%d6
        bcs     .merge_scan_next
        bhi     .merge_better

        cmpa.l  %a1,%a2
        bne     .merge_compare
        movea.l %a0,%a2
.merge_compare:
        movea.l SCORE_PTR_DELTA(%a0),%a3
        cmp.l   (%a3),%d5
        bne     .merge_scan_next
        cmp.l   4(%a3),%d2
        beq     .merge_next
.merge_scan_next:
        addq.l  #4,%a0
        bra     .merge_scan
.merge_better:
        cmpa.l  %a1,%a2
        bne     .merge_shift
        movea.l %a0,%a2
.merge_shift:
        cmpa.l  %a1,%a2
        beq     .merge_next
        lea     -4(%a1),%a0
        movea.l (%a0),%a3
        movea.l SCORE_PTR_DELTA(%a0),%a6
.shift_pair:
        cmpa.l  %a2,%a0
        beq     .merge_insert
        move.l  -4(%a0),(%a0)
        move.l  SCORE_PTR_DELTA-4(%a0),SCORE_PTR_DELTA(%a0)
        subq.l  #4,%a0
        bra     .shift_pair
.merge_insert:
        move.l  %a3,(%a2)
        move.l  %a6,SCORE_PTR_DELTA(%a2)
        move.l  %d6,(%a3)
        move.l  %d5,(%a6)
        move.l  %d2,4(%a6)
.merge_next:
        subq.w  #4,%d7
        bpl     .merge_row

        move.w  #SCORE_PAYLOAD_WORD+(SCORE_BYTES-4)/2,%d4
        bsr     score_read_long
        cmp.l   SCORE_BEST,%d0
        bls     .merge_done
        move.l  %d0,SCORE_BEST
.merge_done:
        rts

/* The persisted pointer's low word is a byte address within work RAM. */
score_pool_word:
        subi.w  #(SCORE_NAME_POOL&0xffff),%d0
        lsr.w   #1,%d0
        move.w  %d0,%d4
        addi.w  #SCORE_PAYLOAD_WORD,%d4
        rts

        .include "cores/cps1/hiscore/asm/score-serial.inc"

score_ranges:
        .long   SCORE_NAME_POOL
        .word   (SCORE_BYTES-4)/2-1
        .long   SCORE_BEST
        .word   1
        .long   0
