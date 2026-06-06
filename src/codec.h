#ifndef CODEC_H
#define CODEC_H
#include <stdio.h>
#include <stdint.h>
#include "quadtree.h"

/* Bits are packed MSB-first: the first bit written becomes bit 7 of the
   first byte, the second becomes bit 6, and so on. The reader must use
   the same order. Partial final bytes are zero-padded on flush. */

typedef struct {
    FILE   *f;
    uint8_t acc;    /* accumulator — bits collected so far in current byte */
    int     nbits;  /* how many bits are in acc (0..7) */
} BitWriter;

void bw_init    (BitWriter *bw, FILE *f);
void bw_put_bit (BitWriter *bw, int bit);       /* bit must be 0 or 1 */
void bw_put_byte(BitWriter *bw, uint8_t byte);  /* emits 8 bits MSB-first */
void bw_flush   (BitWriter *bw);                /* zero-pads and writes final byte */

typedef struct {
    FILE   *f;
    uint8_t acc;    /* current byte being consumed */
    int     nbits;  /* bits still unread in acc (0..7) */
} BitReader;

void    br_init    (BitReader *br, FILE *f);
int     br_get_bit (BitReader *br);       /* returns 0 or 1; -1 on EOF */
uint8_t br_get_byte(BitReader *br);       /* reads 8 bits MSB-first */

int     qt_save(const char *path, const Image *img, const QTNode *root); /* 0 ok */
QTNode *qt_load(const char *path, int *out_w, int *out_h);               /* NULL on error */

#endif
