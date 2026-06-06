#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "image.h"
#include "quadtree.h"
#include "codec.h"

static void test_bit_writer(void) {
    /* Write bits 1,0,1,1 then byte 0xAB (10101011) then flush.
       Total 12 bits: 1011 1010 1011
       Packed MSB-first into 2 bytes:
         byte 0: 1011 1010 = 0xBA
         byte 1: 1011 0000 = 0xB0  (4 zero-padding bits) */
    FILE *f = tmpfile();
    assert(f != NULL);
    BitWriter bw;
    bw_init(&bw, f);
    bw_put_bit(&bw, 1);
    bw_put_bit(&bw, 0);
    bw_put_bit(&bw, 1);
    bw_put_bit(&bw, 1);
    bw_put_byte(&bw, 0xAB);
    bw_flush(&bw);

    rewind(f);
    assert(fgetc(f) == 0xBA);
    assert(fgetc(f) == 0xB0);
    assert(fgetc(f) == EOF);
    fclose(f);

    printf("bit_writer ok\n");
}

static void test_bit_reader(void) {
    /* Write a mixed sequence across byte boundaries:
         bits:  1, 0, 1, 1  (4 bits)
         byte:  0xAB = 1010 1011  (8 bits)
         bits:  1, 1  (2 bits, crosses into next byte)
         byte:  0x3C = 0011 1100  (8 bits)
         flush
       Total 22 bits packed into 3 bytes — read them back and assert
       every bit and byte matches exactly. */
    FILE *f = tmpfile();
    assert(f != NULL);
    BitWriter bw;
    bw_init(&bw, f);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 0);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 1);
    bw_put_byte(&bw, 0xAB);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 1);
    bw_put_byte(&bw, 0x3C);
    bw_flush(&bw);

    rewind(f);
    BitReader br;
    br_init(&br, f);

    /* read back the 4 individual bits */
    assert(br_get_bit(&br) == 1);
    assert(br_get_bit(&br) == 0);
    assert(br_get_bit(&br) == 1);
    assert(br_get_bit(&br) == 1);

    /* read back the byte — crosses a byte boundary in the stream */
    assert(br_get_byte(&br) == 0xAB);

    /* read back the 2 bits */
    assert(br_get_bit(&br) == 1);
    assert(br_get_bit(&br) == 1);

    /* read back the last byte */
    assert(br_get_byte(&br) == 0x3C);

    /* reading past the padding should not crash */
    int pad1 = br_get_bit(&br);
    int pad2 = br_get_bit(&br);
    /* padding bits are 0; further reads hit EOF and return -1 */
    assert(pad1 == 0 && pad2 == 0);

    fclose(f);
    printf("bit_reader ok\n");
}

static void test_region_stats(void) {
    Image *img = image_alloc(4, 4);
    for (int i = 0; i < 16; i++)
        img->pixels[i] = (RGB){100, 150, 200};
    RGB avg; double err;
    err = region_stats(img, 0, 0, 4, 4, &avg);
    assert(err == 0.0);
    assert(avg.r == 100 && avg.g == 150 && avg.b == 200);
    image_free(img);

    img = image_alloc(2, 2);
    img->pixels[0] = (RGB){0,   0,   0  };
    img->pixels[1] = (RGB){255, 255, 255};
    img->pixels[2] = (RGB){255, 255, 255};
    img->pixels[3] = (RGB){0,   0,   0  };
    err = region_stats(img, 0, 0, 2, 2, &avg);
    assert(err == 255.0);
    image_free(img);

    img = image_alloc(4, 1);
    for (int i = 0; i < 4; i++)
        img->pixels[i] = (RGB){(unsigned char)i, 0, 0};
    err = region_stats(img, 0, 0, 4, 1, &avg);
    assert(err == 3.0);
    image_free(img);

    printf("region_stats ok\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        test_bit_writer();
        test_bit_reader();
        test_region_stats();
        return 0;
    }

    const char *input    = argv[1];
    int         threshold = 25;
    int         min_size  = 2;
    const char *outdir    = "out";

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--threshold") == 0 && i + 1 < argc)
            threshold = atoi(argv[++i]);
        else if (strcmp(argv[i], "--min-size") == 0 && i + 1 < argc)
            min_size = atoi(argv[++i]);
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
            outdir = argv[++i];
    }

    Image *img = load_ppm(input);
    if (!img) { fprintf(stderr, "error: could not load %s\n", input); return 1; }

    QTNode *root = build(img, 0, 0, img->width, img->height, threshold, min_size);
    printf("threshold %3d  min-size %d  leaves %d\n",
           threshold, min_size, count_leaves(root));

    Image *out = image_alloc(img->width, img->height);
    reconstruct(root, out);

    char outpath[512];
    snprintf(outpath, sizeof(outpath), "%s/recon_live.ppm", outdir);
    if (save_ppm(outpath, out) != 0)
        fprintf(stderr, "error: could not save %s\n", outpath);
    else
        printf("saved %s (%dx%d)\n", outpath, out->width, out->height);

    /* serialize to .qt and report sizes */
    char qtpath[512];
    snprintf(qtpath, sizeof(qtpath), "%s/image.qt", outdir);
    if (qt_save(qtpath, img, root) != 0) {
        fprintf(stderr, "error: could not save %s\n", qtpath);
    } else {
        long raw_bytes = (long)img->width * img->height * 3;
        FILE *qf = fopen(qtpath, "rb");
        fseek(qf, 0, SEEK_END);
        long qt_bytes = ftell(qf);
        fclose(qf);
        printf("raw %ld bytes  .qt %ld bytes  (ratio %.1fx)\n",
               raw_bytes, qt_bytes, (double)raw_bytes / qt_bytes);
    }

    /* deserialize and reconstruct from .qt to verify */
    int dw, dh;
    QTNode *loaded = qt_load(qtpath, &dw, &dh);
    if (!loaded) {
        fprintf(stderr, "error: could not load %s\n", qtpath);
    } else {
        Image *from_qt = image_alloc(dw, dh);
        reconstruct(loaded, from_qt);
        char frompath[512];
        snprintf(frompath, sizeof(frompath), "%s/recon_fromqt.ppm", outdir);
        if (save_ppm(frompath, from_qt) != 0)
            fprintf(stderr, "error: could not save %s\n", frompath);
        else
            printf("saved %s (%dx%d)\n", frompath, dw, dh);
        free_tree(loaded);
        image_free(from_qt);
    }

    free_tree(root);
    image_free(out);
    image_free(img);
    return 0;
}
