/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PORT,          0x501001
        .equ SCORE_CONTROL,        2
        .ifndef SCORE_ROW_BYTES
        .ifdef SCORE_FIXED_RANK
        .equ SCORE_ROW_BYTES,     12
        .else
        .equ SCORE_ROW_BYTES,     8
        .endif
        .endif
        .equ SCORE_ROW_WORDS,     SCORE_ROW_BYTES/2
        .ifdef SCORE_BEST
        .ifdef SCORE_UNPACKED_BCD
        .equ SCORE_BEST_BYTES,    8
        .else
        .equ SCORE_BEST_BYTES,    4
        .endif
        .endif
        .ifndef SCORE_BYTES
        .ifdef SCORE_BEST
        .equ SCORE_BYTES,         SCORE_ROWS*SCORE_ROW_BYTES+SCORE_BEST_BYTES
        .else
        .equ SCORE_BYTES,         SCORE_ROWS*SCORE_ROW_BYTES
        .endif
        .endif
        .equ SCORE_HEADER_WORD,   0x040
        .equ SCORE_CRC_WORD,      0x042
        .equ SCORE_PAYLOAD_WORD,  0x043
        .equ SCORE_MARKER_WORD,   0x3ff
        .equ SCORE_MARKER,        0x4853

/* Like CPS2, validate the complete image before applying any of it. Stream
 * twice on restore to avoid allocating game RAM or a large stack buffer. */
score_restore:
        move.w  %sr,-(%sp)
        movem.l %d0-%d6/%a0-%a1/%a4,-(%sp)
        lea     SCORE_PORT,%a4
        move.b  #1,SCORE_CONTROL(%a4)
        bsr     score_validate_record
        bne     .restore_done

        moveq   #SCORE_PAYLOAD_WORD,%d4
        lea     score_ranges(%pc),%a1
.restore_range:
        movea.l (%a1)+,%a0
        cmpa.l  #0,%a0
        beq     .restore_done
        move.w  (%a1)+,%d5
.restore_word:
        bsr     score_read_word
        move.w  %d0,(%a0)+
        addq.w  #1,%d4
        dbra    %d5,.restore_word
        bra     .restore_range
.restore_done:
        .ifdef SCORE_FIXED_RANK
        /* The editor's highlight flag is transient. */
        lea     SCORE_FIRST,%a0
        moveq   #SCORE_ROWS-1,%d5
.restore_clear_highlight:
        clr.b   11(%a0)
        lea     SCORE_ROW_BYTES(%a0),%a0
        dbra    %d5,.restore_clear_highlight
        .endif
        clr.b   SCORE_CONTROL(%a4)
        movem.l (%sp)+,%d0-%d6/%a0-%a1/%a4
        move.w  (%sp)+,%ccr
        rts

score_validate_record:                  /* Z=complete and valid */
        move.w  #SCORE_MARKER_WORD,%d4
        bsr     score_read_word
        cmpi.w  #SCORE_MARKER,%d0
        bne     .validate_done
        moveq   #SCORE_HEADER_WORD,%d4
        bsr     score_read_word
        cmpi.w  #SCORE_PROFILE,%d0
        bne     .validate_done
        move.w  #0xffff,%d6
        bsr     score_crc_word
        addq.w  #1,%d4
        bsr     score_read_word
        cmpi.w  #SCORE_BYTES,%d0
        bne     .validate_done
        bsr     score_crc_word
        moveq   #SCORE_PAYLOAD_WORD,%d4
        move.w  #SCORE_BYTES/2-1,%d5
.read_crc:
        bsr     score_read_word
        bsr     score_crc_word
        addq.w  #1,%d4
        dbra    %d5,.read_crc
        moveq   #SCORE_CRC_WORD,%d4
        bsr     score_read_word
        cmp.w   %d6,%d0
.validate_done:
        rts

score_save:
        move.w  %sr,-(%sp)
        movem.l %d0-%d7/%a0-%a4/%a6,-(%sp)
        lea     SCORE_PORT,%a4
        move.b  #1,SCORE_CONTROL(%a4)
        btst    #0,SCORE_CONTROL(%a4)
        beq     .save_begin
        bsr     score_merge
.save_begin:
        moveq   #0,%d7                  /* keep the merge pending on failure */
        move.w  #0x1300,%d1             /* EWEN */
        bsr     score_send_header
        clr.b   (%a4)
        move.w  #SCORE_MARKER_WORD,%d4
        moveq   #0,%d0
        bsr     score_write_word
        bne     .save_done

        move.w  #0xffff,%d6
        moveq   #SCORE_HEADER_WORD,%d4
        move.w  #SCORE_PROFILE,%d0
        bsr     score_store_crc_word
        bne     .save_done
        move.w  #SCORE_BYTES,%d0
        bsr     score_store_crc_word
        bne     .save_done

        moveq   #SCORE_PAYLOAD_WORD,%d4
        lea     score_ranges(%pc),%a1
        .ifdef SCORE_RANK_POINTERS
        /* Store ranked eight-byte rows in display order so restore can
         * use the canonical pointers that the game sets at startup. */
        lea     SCORE_RANK_POINTERS,%a2
        lea     SCORE_ROWS*SCORE_RANK_POINTER_BYTES(%a2),%a3
.save_rank:
        .if SCORE_RANK_POINTER_BYTES == 2
        movea.w (%a2)+,%a0
        .else
        movea.l (%a2)+,%a0
        .endif
        moveq   #SCORE_ROW_WORDS-2,%d5
.save_rank_word:
        move.w  (%a0)+,%d0
        bsr     score_store_crc_word
        bne     .save_done
        dbra    %d5,.save_rank_word
        move.w  (%a0),%d0
        .ifdef SCORE_RANK_LOW_WORD_MASK
        andi.w  #SCORE_RANK_LOW_WORD_MASK,%d0
        .endif
        bsr     score_store_crc_word
        bne     .save_done
        cmpa.l  %a3,%a2
        bne     .save_rank
        addq.l  #6,%a1                   /* skip the row-pool descriptor */
        .endif
.save_range:
        movea.l (%a1)+,%a0
        cmpa.l  #0,%a0
        beq     .save_commit
        move.w  (%a1)+,%d5
.save_word:
        move.w  (%a0)+,%d0
        bsr     score_store_crc_word
        bne     .save_done
        dbra    %d5,.save_word
        bra     .save_range
.save_commit:
        moveq   #SCORE_CRC_WORD,%d4
        move.w  %d6,%d0
        bsr     score_write_word
        bne     .save_done
        move.w  #SCORE_MARKER_WORD,%d4
        move.w  #SCORE_MARKER,%d0
        bsr     score_write_word
        bne     .save_done
        moveq   #2,%d7                  /* committed, clear merge pending */
.save_done:
        move.w  #0x1000,%d1             /* EWDS */
        bsr     score_send_header
        clr.b   (%a4)
        move.b  %d7,SCORE_CONTROL(%a4)
        movem.l (%sp)+,%d0-%d7/%a0-%a4/%a6
        move.w  (%sp)+,%ccr
        rts

        .ifndef SCORE_CUSTOM_MERGE
/* After a snapshot load, fold the current EEPROM rows into the finalized
 * live table before replacing the record. Work from lowest rank to highest
 * so an incumbent stays ahead of an equally scoring row from the snapshot.
 * For fixed-rank rows, bytes 9 and 10 belong to the slot. Byte 8 follows
 * the record and byte 11 is the live editor highlight. Sixteen-byte rows
 * carry all their bytes with the record. */
score_merge:
        bsr     score_validate_record
        bne     .merge_done
        lea     SCORE_FIRST,%a0
        lea     SCORE_ROWS*SCORE_ROW_BYTES(%a0),%a1
        move.w  #SCORE_PAYLOAD_WORD+(SCORE_ROWS-1)*SCORE_ROW_WORDS,%d4
        moveq   #SCORE_ROWS-1,%d7
.merge_row:
        bsr     score_read_long
        movea.l %d0,%a3
        bsr     score_read_long
        move.l  %d0,%d5
        .ifdef SCORE_FIXED_RANK
        bsr     score_read_long
        move.l  %d0,%d1
        rol.l   #8,%d1                  /* stage in the low byte */
        .endif
        .if SCORE_ROW_BYTES == 16
        bsr     score_read_long
        movea.l %d0,%a6
        bsr     score_read_long
        move.l  %d0,%d2
        move.l  %a6,%d1
        .endif
        .if SCORE_VALUE_OFFSET
        move.l  %d5,%d6
        .else
        move.l  %a3,%d6
        .endif
        movea.l %a0,%a2
        movea.l %a1,%a6
.merge_scan:
        cmpa.l  %a1,%a2
        beq     .merge_shift
        .ifdef SCORE_UNPACKED_BCD
        bsr     score_compare_rank
        .else
        cmp.l   SCORE_VALUE_OFFSET(%a2),%d6
        .endif
        .ifdef SCORE_SIGNED_RANK
        blt     .merge_scan_next
        .else
        bcs     .merge_scan_next
        .endif
        cmpa.l  %a1,%a6
        bne     .merge_compare
        movea.l %a2,%a6
.merge_compare:
        move.l  %a3,%d0
        cmp.l   (%a2),%d0
        bne     .merge_lower
        cmp.l   4(%a2),%d5
        .ifdef SCORE_FIXED_RANK
        bne     .merge_lower
        cmp.b   8(%a2),%d1
        .endif
        .if SCORE_ROW_BYTES == 16
        bne     .merge_lower
        .ifdef SCORE_UNPACKED_BCD
        cmp.l   8(%a2),%d1
        bne     .merge_lower
        cmp.l   12(%a2),%d2
        .else
        move.l  %d1,%d0
        swap    %d0
        cmp.w   8(%a2),%d0              /* character and stage */
        .endif
        .endif
        beq     .merge_next             /* same score, initials and metadata */
.merge_lower:
        .ifdef SCORE_UNPACKED_BCD
        bsr     score_compare_rank
        .else
        cmp.l   SCORE_VALUE_OFFSET(%a2),%d6
        .endif
        .ifdef SCORE_SIGNED_RANK
        bgt     .merge_shift
        .else
        bhi     .merge_shift
        .endif
.merge_scan_next:
        .if SCORE_ROW_BYTES > 8
        lea     SCORE_ROW_BYTES(%a2),%a2
        .else
        addq.l  #SCORE_ROW_BYTES,%a2
        .endif
        bra     .merge_scan
.merge_shift:
        cmpa.l  %a1,%a6
        beq     .merge_next
        lea     -SCORE_ROW_BYTES(%a1),%a2
.merge_shift_row:
        cmpa.l  %a6,%a2
        beq     .merge_insert
        move.l  -SCORE_ROW_BYTES(%a2),(%a2)
        move.l  4-SCORE_ROW_BYTES(%a2),4(%a2)
        .ifdef SCORE_FIXED_RANK
        move.b  8-SCORE_ROW_BYTES(%a2),8(%a2)
        move.b  11-SCORE_ROW_BYTES(%a2),11(%a2)
        .endif
        .if SCORE_ROW_BYTES == 16
        move.l  8-SCORE_ROW_BYTES(%a2),8(%a2)
        move.l  12-SCORE_ROW_BYTES(%a2),12(%a2)
        .endif
        .if SCORE_ROW_BYTES > 8
        lea     -SCORE_ROW_BYTES(%a2),%a2
        .else
        subq.l  #SCORE_ROW_BYTES,%a2
        .endif
        bra     .merge_shift_row
.merge_insert:
        move.l  %a3,(%a6)
        move.l  %d5,4(%a6)
        .ifdef SCORE_FIXED_RANK
        move.b  %d1,8(%a6)
        clr.b   11(%a6)
        .endif
        .if SCORE_ROW_BYTES == 16
        move.l  %d1,8(%a6)
        move.l  %d2,12(%a6)
        .endif
.merge_next:
        .if SCORE_ROW_BYTES > 8
        subi.w  #SCORE_ROW_BYTES,%d4
        .else
        subq.w  #SCORE_ROW_BYTES,%d4
        .endif
        dbra    %d7,.merge_row

        .ifdef SCORE_BEST
        move.w  #SCORE_PAYLOAD_WORD+SCORE_ROWS*SCORE_ROW_WORDS,%d4
        bsr     score_read_long
        .ifdef SCORE_UNPACKED_BCD
        move.l  %d0,%d5
        bsr     score_read_long
        cmp.l   SCORE_BEST,%d5
        bcs     .merge_done
        bhi     .merge_best
        cmp.l   SCORE_BEST+4,%d0
        bls     .merge_done
.merge_best:
        move.l  %d5,SCORE_BEST
        move.l  %d0,SCORE_BEST+4
        .else
        cmp.l   SCORE_BEST,%d0
        bls     .merge_done
        move.l  %d0,SCORE_BEST
        .endif
        .endif
.merge_done:
        rts
        .ifdef SCORE_UNPACKED_BCD
/* Compare the first four digits, then the remaining four on a tie. */
score_compare_rank:
        cmp.l   (%a2),%d6
        bne     .compare_rank_done
        cmp.l   4(%a2),%d5
.compare_rank_done:
        rts
        .endif
        .endif

score_read_long:
        bsr     score_read_word
        addq.w  #1,%d4
        move.w  %d0,-(%sp)
        bsr     score_read_word
        addq.w  #1,%d4
        swap    %d0
        move.w  (%sp)+,%d0
        swap    %d0
        rts

score_store_crc_word:
        bsr     score_crc_word
        bsr     score_write_word
        bne     .store_done
        addq.w  #1,%d4
        moveq   #0,%d2
.store_done:
        rts

/* CRC-16/CCITT-FALSE, logical bytes in CPU order. */
score_crc_word:
        move.w  %d0,-(%sp)
        move.w  %d0,%d1
        moveq   #15,%d3
.crc_bit:
        add.w   %d1,%d1
        scs     %d2
        add.w   %d6,%d6
        scs     %d0
        eor.b   %d2,%d0
        beq     .crc_next
        eori.w  #0x1021,%d6
.crc_next:
        dbra    %d3,.crc_bit
        move.w  (%sp)+,%d0
        rts

/* EEPROM host dumps are low byte first. Swap once at the serial boundary. */
score_read_word:                         /* D4 address, returns D0.W */
        move.w  #0x1800,%d1
        or.w    %d4,%d1
        bsr     score_send_header
        moveq   #0,%d0
        moveq   #0,%d2
        moveq   #15,%d3
.read_bit:
        move.b  #0x80,(%a4)
        move.b  #0xc0,(%a4)
        move.b  (%a4),%d2
        andi.b  #1,%d2
        add.w   %d0,%d0
        or.w    %d2,%d0
        dbra    %d3,.read_bit
        clr.b   (%a4)
        ror.w   #8,%d0
        rts

score_write_word:                        /* D4 address, D0.W data, Z=ready */
        move.w  #0x1400,%d1
        or.w    %d4,%d1
        bsr     score_send_header
        move.w  %d0,%d1
        ror.w   #8,%d1
        moveq   #15,%d3
        bsr     score_send_bits
        clr.b   (%a4)
        move.b  #0x80,(%a4)
        move.w  #255,%d3
.wait_ready:
        btst    #0,(%a4)
        dbne    %d3,.wait_ready
        seq     %d3
        clr.b   (%a4)
        tst.b   %d3
        rts

score_send_header:
        clr.b   (%a4)
        move.b  #0x80,(%a4)              /* zero primer before the start bit */
        move.b  #0xc0,(%a4)
        lsl.w   #3,%d1
        moveq   #12,%d3
score_send_bits:
        add.w   %d1,%d1
        scs     %d2
        andi.b  #1,%d2
        ori.b   #0x80,%d2
        move.b  %d2,(%a4)
        ori.b   #0x40,%d2
        move.b  %d2,(%a4)
        dbra    %d3,score_send_bits
        rts
