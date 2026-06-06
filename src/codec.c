#include <stdlib.h>
#include "codec.h"

/* ── bit writer ─────────────────────────────────────────────────────────── */

void bw_init(BitWriter *bw, FILE *f) {
    bw->f     = f;
    bw->acc   = 0;
    bw->nbits = 0;
}

void bw_put_bit(BitWriter *bw, int bit) {
    /* shift accumulator left, place the new bit in position (7 - nbits) */
    bw->acc = (uint8_t)((bw->acc << 1) | (bit & 1));
    bw->nbits++;
    if (bw->nbits == 8) {
        fputc(bw->acc, bw->f);
        bw->acc   = 0;
        bw->nbits = 0;
    }
}

void bw_put_byte(BitWriter *bw, uint8_t byte) {
    /* emit all 8 bits MSB-first */
    for (int i = 7; i >= 0; i--)
        bw_put_bit(bw, (byte >> i) & 1);
}

void bw_flush(BitWriter *bw) {
    if (bw->nbits > 0) {
        /* pad remaining bit slots with 0s by shifting left */
        bw->acc = (uint8_t)(bw->acc << (8 - bw->nbits));
        fputc(bw->acc, bw->f);
        bw->acc   = 0;
        bw->nbits = 0;
    }
}

/* ── bit reader ─────────────────────────────────────────────────────────── */

void br_init(BitReader *br, FILE *f) {
    br->f     = f;
    br->acc   = 0;
    br->nbits = 0;
}

int br_get_bit(BitReader *br) {
    if (br->nbits == 0) {
        int c = fgetc(br->f);
        if (c == EOF)
            return -1;
        br->acc   = (uint8_t)c;
        br->nbits = 8;
    }
    /* extract MSB */
    int bit   = (br->acc >> 7) & 1;
    br->acc   = (uint8_t)(br->acc << 1);
    br->nbits--;
    return bit;
}

uint8_t br_get_byte(BitReader *br) {
    uint8_t val = 0;
    for (int i = 7; i >= 0; i--)
        val |= (uint8_t)((br_get_bit(br) & 1) << i);
    return val;
}
