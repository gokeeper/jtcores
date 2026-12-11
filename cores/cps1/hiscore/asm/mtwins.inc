/* SPDX-License-Identifier: GPL-3.0-or-later */
        .text
        .equ SCORE_PROFILE,       0x0112
        .equ SCORE_ROWS,          100
        .equ SCORE_NAMED_ROWS,    10
        .equ SCORE_FIRST,         0xff12c8
        .equ SCORE_LABELS,        0xff9168
        .equ SCORE_BEST,          0xffe006
        .equ SCORE_BYTES,         (SCORE_ROWS+SCORE_NAMED_ROWS+1)*4
        .equ SCORE_CUSTOM_MERGE,  1

        .globl score_init, score_results_end
score_init:
        moveq   #SCORE_NAMED_ROWS-1,%d0
.init_label:
        move.l  (%a0)+,(%a1)+
        dbra    %d0,.init_label
        bra     score_restore

score_results_end:
        /* The game writes rank 100 without displaying it in the results. */
        tst.b   -0x7086(%a5)
        beq.s   .results_done
        bsr     score_save
.results_done:
        moveq   #16,%d0
        jsr     0x7f4
        jmp     SCORE_RESULTS_RETURN

/* The game ranks 100 scores and shows labels for the top ten. Shift the
 * labels alongside those ten scores, as the native scorer does. */
score_merge:
        bsr     score_validate_record
        bne     .merge_done
        lea     SCORE_FIRST,%a0
        lea     SCORE_ROWS*4(%a0),%a1
        lea     SCORE_LABELS,%a6
        move.w  #SCORE_PAYLOAD_WORD+(SCORE_ROWS-1)*2,%d4
        moveq   #SCORE_ROWS-1,%d7
.read_rank:
        bsr     score_read_long
        move.l  %d0,%d6
        move.l  #0x02200220,%d5          /* blank label for an unnamed score */
        cmpi.w  #SCORE_NAMED_ROWS,%d7
        bcc.s   .search_rank
        move.w  %d4,-(%sp)
        move.w  %d7,%d4
        add.w   %d4,%d4
        addi.w  #SCORE_PAYLOAD_WORD+SCORE_ROWS*2,%d4
        bsr     score_read_long
        move.l  %d0,%d5
        move.w  (%sp)+,%d4
.search_rank:
        movea.l %a0,%a2
        movea.l %a1,%a3
.scan_rank:
        cmpa.l  %a1,%a2
        beq.s   .insert_rank
        cmp.l   (%a2),%d6
        bcs.s   .scan_next
        cmpa.l  %a1,%a3
        bne.s   .check_score
        movea.l %a2,%a3
.check_score:
        cmp.l   (%a2),%d6
        bhi.s   .insert_rank
        cmpi.w  #SCORE_NAMED_ROWS,%d7
        bcc.s   .merge_next
        move.l  %a2,%d1
        sub.l   %a0,%d1
        cmpi.w  #SCORE_NAMED_ROWS*4,%d1
        bcc.s   .insert_rank
        cmp.l   (%a6,%d1.w),%d5
        beq.s   .merge_next
.scan_next:
        addq.l  #4,%a2
        bra.s   .scan_rank
.insert_rank:
        cmpa.l  %a1,%a3
        beq.s   .merge_next
        lea     -4(%a1),%a2
.shift_score:
        cmpa.l  %a3,%a2
        beq.s   .write_score
        move.l  -4(%a2),(%a2)
        subq.l  #4,%a2
        bra.s   .shift_score
.write_score:
        move.l  %d6,(%a3)
        move.l  %a3,%d1
        sub.l   %a0,%d1
        cmpi.w  #SCORE_NAMED_ROWS*4,%d1
        bcc.s   .merge_next
        lea     (%a6,%d1.w),%a3
        lea     (SCORE_NAMED_ROWS-1)*4(%a6),%a2
.shift_label:
        cmpa.l  %a3,%a2
        beq.s   .write_label
        move.l  -4(%a2),(%a2)
        subq.l  #4,%a2
        bra.s   .shift_label
.write_label:
        move.l  %d5,(%a3)
.merge_next:
        subq.w  #4,%d4
        dbra    %d7,.read_rank
        move.w  #SCORE_PAYLOAD_WORD+(SCORE_ROWS+SCORE_NAMED_ROWS)*2,%d4
        bsr     score_read_long
        cmp.l   SCORE_BEST,%d0
        bls.s   .merge_done
        move.l  %d0,SCORE_BEST
.merge_done:
        rts

score_ranges:
        .long   SCORE_FIRST
        .word   SCORE_ROWS*2-1
        .long   SCORE_LABELS
        .word   SCORE_NAMED_ROWS*2-1
        .long   SCORE_BEST
        .word   4/2-1
        .long   0

        .include "cores/cps1/hiscore/asm/score-serial.inc"
