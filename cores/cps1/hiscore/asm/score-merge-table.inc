/* SPDX-License-Identifier: GPL-3.0-or-later */

/* Fold an EEPROM table into its live counterpart, starting at the lowest
 * rank. The stack holds one candidate row. The identity length can exclude
 * padding and transient flags. Rank sizes 1, 4 and 8 are unsigned.
 * An optional highlight index follows the displayed record as it moves.
 * A fixed prefix belongs to the rank slot, outside the row identity.
 * Set clear_tail to 1 for a trailing long or 2 for a trailing word. */
        .macro score_merge_table label, first, rows, stride, word, rank, rank_bytes, identity, ascending=0, clear_tail=0, highlight=0, prefix=0, secondary=0
\label:
        lea     \first,%a0
        lea     \rows*\stride(%a0),%a1
        lea     -\stride(%sp),%sp
        move.w  #\word+(\rows-1)*\stride/2,%d4
        moveq   #\rows-1,%d7
.Lread\@:
        movea.l %sp,%a3
        moveq   #\stride/2-1,%d5
.Lread_word\@:
        bsr     score_read_word
        move.w  %d0,(%a3)+
        addq.w  #1,%d4
        dbra    %d5,.Lread_word\@
        movea.l %a0,%a2
        movea.l %a1,%a6
.Lscan\@:
        cmpa.l  %a1,%a2
        beq     .Lshift\@
        .if \rank_bytes == 1
        move.b  \rank(%sp),%d0
        cmp.b   \rank(%a2),%d0
        .else
        move.l  \rank(%sp),%d0
        cmp.l   \rank(%a2),%d0
        .if \rank_bytes == 8
        bne     .Lrank\@
        move.l  \rank+4(%sp),%d0
        cmp.l   \rank+4(%a2),%d0
.Lrank\@:
        .endif
        .endif
        .if \secondary
        bne     .Ltiebreak_done\@
        move.b  \secondary(%sp),%d0
        bpl     .Lcandidate_abs\@
        neg.b   %d0
.Lcandidate_abs\@:
        move.b  \secondary(%a2),%d1
        bpl     .Lincumbent_abs\@
        neg.b   %d1
.Lincumbent_abs\@:
        cmp.b   %d1,%d0
.Ltiebreak_done\@:
        .endif
        .if \ascending
        bhi     .Lscan_next\@
        bcs     .Lbetter\@
        .else
        bcs     .Lscan_next\@
        bhi     .Lbetter\@
        .endif
        cmpa.l  %a1,%a6
        bne     .Lcompare\@
        movea.l %a2,%a6
.Lcompare\@:
        moveq   #\identity-1,%d5
        .if \prefix
        lea     \prefix(%a2),%a3
        .else
        movea.l %a2,%a3
        .endif
        moveq   #\prefix,%d1
.Lidentity\@:
        move.b  (%sp,%d1.w),%d0
        cmp.b   (%a3)+,%d0
        bne     .Lscan_next\@
        addq.w  #1,%d1
        dbra    %d5,.Lidentity\@
        bra     .Lnext\@
.Lscan_next\@:
        lea     \stride(%a2),%a2
        bra     .Lscan\@
.Lbetter\@:
        cmpa.l  %a1,%a6
        bne     .Lshift\@
        movea.l %a2,%a6
.Lshift\@:
        cmpa.l  %a1,%a6
        beq     .Lnext\@
        .if \highlight
        moveq   #0,%d0
        move.b  \highlight,%d0
        cmpi.w  #\rows,%d0
        bcc     .Lshift_table\@
        mulu.w  #\stride,%d0
        lea     (%a0,%d0.w),%a3
        cmpa.l  %a6,%a3
        bcs     .Lshift_table\@
        addq.b  #1,\highlight
.Lshift_table\@:
        .endif
        .if \prefix
        lea     -\stride(%a1),%a2
.Lshift_row\@:
        cmpa.l  %a6,%a2
        beq     .Linsert\@
        .set    .Loffset\@,\prefix
        .rept   (\stride-\prefix)/4
        move.l  .Loffset\@-\stride(%a2),.Loffset\@(%a2)
        .set    .Loffset\@,.Loffset\@+4
        .endr
        lea     -\stride(%a2),%a2
        bra     .Lshift_row\@
        .else
        movea.l %a1,%a2
        lea     -\stride(%a1),%a3
.Lshift_long\@:
        cmpa.l  %a6,%a3
        beq     .Linsert\@
        move.l  -(%a3),-(%a2)
        bra     .Lshift_long\@
        .endif
.Linsert\@:
        movea.l %sp,%a3
        .if \clear_tail == 1
        clr.l   \stride-4(%a3)
        .endif
        .if \clear_tail == 2
        clr.w   \stride-2(%a3)
        .endif
        .if \prefix
        lea     \prefix(%a3),%a3
        lea     \prefix(%a6),%a6
        .endif
        moveq   #(\stride-\prefix)/4-1,%d5
.Linsert_long\@:
        move.l  (%a3)+,(%a6)+
        dbra    %d5,.Linsert_long\@
.Lnext\@:
        subi.w  #\stride,%d4
        dbra    %d7,.Lread\@
        lea     \stride(%sp),%sp
        rts
        .endm
