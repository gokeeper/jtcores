/* SPDX-License-Identifier: GPL-3.0-or-later */

        .equ SCORE_PORT,          0x501001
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
        move.w  #SCORE_MARKER_WORD,%d4
        bsr     score_read_word
        cmpi.w  #SCORE_MARKER,%d0
        bne     .restore_done
        moveq   #SCORE_HEADER_WORD,%d4
        bsr     score_read_word
        cmpi.w  #SCORE_PROFILE,%d0
        bne     .restore_done
        move.w  #0xffff,%d6
        bsr     score_crc_word
        addq.w  #1,%d4
        bsr     score_read_word
        cmpi.w  #SCORE_BYTES,%d0
        bne     .restore_done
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
        movem.l (%sp)+,%d0-%d6/%a0-%a1/%a4
        move.w  (%sp)+,%ccr
        rts

score_save:
        move.w  %sr,-(%sp)
        movem.l %d0-%d6/%a0-%a1/%a4,-(%sp)
        lea     SCORE_PORT,%a4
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
.save_done:
        move.w  #0x1000,%d1             /* EWDS */
        bsr     score_send_header
        clr.b   (%a4)
        movem.l (%sp)+,%d0-%d6/%a0-%a1/%a4
        move.w  (%sp)+,%ccr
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
