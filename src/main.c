#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include "image.h"
#include "quadtree.h"
#include "codec.h"
#include "metrics.h"

/* ── unit tests ─────────────────────────────────────────────────────────── */

static void test_bit_writer(void) {
    FILE *f = tmpfile();
    assert(f != NULL);
    BitWriter bw;
    bw_init(&bw, f);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 0);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 1);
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
    FILE *f = tmpfile();
    assert(f != NULL);
    BitWriter bw; bw_init(&bw, f);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 0);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 1);
    bw_put_byte(&bw, 0xAB);
    bw_put_bit(&bw, 1); bw_put_bit(&bw, 1);
    bw_put_byte(&bw, 0x3C);
    bw_flush(&bw);
    rewind(f);
    BitReader br; br_init(&br, f);
    assert(br_get_bit(&br) == 1); assert(br_get_bit(&br) == 0);
    assert(br_get_bit(&br) == 1); assert(br_get_bit(&br) == 1);
    assert(br_get_byte(&br) == 0xAB);
    assert(br_get_bit(&br) == 1); assert(br_get_bit(&br) == 1);
    assert(br_get_byte(&br) == 0x3C);
    int pad1 = br_get_bit(&br), pad2 = br_get_bit(&br);
    assert(pad1 == 0 && pad2 == 0);
    fclose(f);
    printf("bit_reader ok\n");
}

static void test_region_stats(void) {
    Image *img = image_alloc(4, 4);
    for (int i = 0; i < 16; i++) img->pixels[i] = (RGB){100, 150, 200};
    RGB avg; double err;
    err = region_stats(img, 0, 0, 4, 4, &avg);
    assert(err == 0.0);
    assert(avg.r == 100 && avg.g == 150 && avg.b == 200);
    image_free(img);

    img = image_alloc(2, 2);
    img->pixels[0] = (RGB){0,0,0}; img->pixels[1] = (RGB){255,255,255};
    img->pixels[2] = (RGB){255,255,255}; img->pixels[3] = (RGB){0,0,0};
    err = region_stats(img, 0, 0, 2, 2, &avg);
    assert(err == 255.0);
    image_free(img);

    img = image_alloc(4, 1);
    for (int i = 0; i < 4; i++) img->pixels[i] = (RGB){(unsigned char)i, 0, 0};
    err = region_stats(img, 0, 0, 4, 1, &avg);
    assert(err == 3.0);
    image_free(img);
    printf("region_stats ok\n");
}

/* ── helpers ─────────────────────────────────────────────────────────────── */

static long file_size(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}

/* Run one threshold: build → save .qt → reconstruct → compute metrics.
   Writes recon_live.ppm and image.qt into outdir. */
static void run_threshold(const Image *img, int threshold, int min_size,
                          const char *outdir) {
    char qtpath[512], reconpath[512];
    snprintf(qtpath,   sizeof(qtpath),   "%s/image.qt",       outdir);
    snprintf(reconpath,sizeof(reconpath),"%s/recon_live.ppm",  outdir);

    QTNode *root = build(img, 0, 0, img->width, img->height, threshold, min_size);
    Image  *out  = image_alloc(img->width, img->height);
    reconstruct(root, out);
    save_image(reconpath, out);
    qt_save(qtpath, img, root);

    long raw_bytes = (long)img->width * img->height * 3;
    long qt_bytes  = file_size(qtpath);
    double m       = mse(img, out);
    double p       = psnr(m);
    double ratio   = compression_ratio(raw_bytes, qt_bytes);

    if (isinf(p))
        printf("%-7d %-8d %-10ld %-12.1f inf\n",
               threshold, count_leaves(root), qt_bytes, ratio);
    else
        printf("%-7d %-8d %-10ld %-12.1f %.1f\n",
               threshold, count_leaves(root), qt_bytes, ratio, p);

    free_tree(root);
    image_free(out);
}

/* ── web asset emitter ───────────────────────────────────────────────────── */

/* Emit per-threshold PNGs + stats.json into webdir.
   ratio and qt_bytes always come from the .qt bitstream — never PNG size. */
static void web_emit(const Image *img, int min_size, const char *webdir) {
    int thresholds[] = {0, 10, 25, 50, 100};
    int n = (int)(sizeof(thresholds) / sizeof(thresholds[0]));

    /* save original as reference */
    char origpath[512];
    snprintf(origpath, sizeof(origpath), "%s/original.png", webdir);
    save_image(origpath, img);
    printf("saved %s\n", origpath);

    /* open stats.json for writing */
    char jsonpath[512];
    snprintf(jsonpath, sizeof(jsonpath), "%s/stats.json", webdir);
    FILE *jf = fopen(jsonpath, "w");
    if (!jf) { fprintf(stderr, "error: cannot write %s\n", jsonpath); return; }

    fprintf(jf, "{\n");
    fprintf(jf, "  \"image\": \"original.png\",\n");
    fprintf(jf, "  \"width\": %d,\n", img->width);
    fprintf(jf, "  \"height\": %d,\n", img->height);
    fprintf(jf, "  \"entries\": [\n");

    char qtpath[512];
    snprintf(qtpath, sizeof(qtpath), "%s/_tmp.qt", webdir);

    for (int i = 0; i < n; i++) {
        int t = thresholds[i];
        char pngpath[512], fname[64];
        snprintf(fname,   sizeof(fname),   "t%d.png", t);
        snprintf(pngpath, sizeof(pngpath), "%s/%s", webdir, fname);

        QTNode *root = build(img, 0, 0, img->width, img->height, t, min_size);
        Image  *out  = image_alloc(img->width, img->height);
        reconstruct(root, out);
        save_image(pngpath, out);
        qt_save(qtpath, img, root);

        long raw_bytes = (long)img->width * img->height * 3;
        long qt_bytes  = file_size(qtpath);
        int  leaves    = count_leaves(root);
        double ratio   = compression_ratio(raw_bytes, qt_bytes);
        double m       = mse(img, out);
        double p       = psnr(m);

        printf("  t=%-3d  leaves=%-6d  qt=%ld bytes  ratio=%.1fx  PSNR=%.1f dB\n",
               t, leaves, qt_bytes, ratio, isinf(p) ? 0.0 : p);

        /* JSON entry — use null for infinite PSNR (JSON has no infinity) */
        const char *comma = (i < n - 1) ? "," : "";
        if (isinf(p))
            fprintf(jf, "    { \"threshold\": %d, \"file\": \"%s\", "
                        "\"leaves\": %d, \"qt_bytes\": %ld, "
                        "\"ratio\": %.2f, \"psnr\": null }%s\n",
                    t, fname, leaves, qt_bytes, ratio, comma);
        else
            fprintf(jf, "    { \"threshold\": %d, \"file\": \"%s\", "
                        "\"leaves\": %d, \"qt_bytes\": %ld, "
                        "\"ratio\": %.2f, \"psnr\": %.1f }%s\n",
                    t, fname, leaves, qt_bytes, ratio, p, comma);

        free_tree(root);
        image_free(out);
    }
    fprintf(jf, "  ]\n}\n");
    fclose(jf);
    remove(qtpath);   /* remove temp .qt */
    printf("saved %s\n", jsonpath);
}

/* ── main ────────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
    if (argc < 2) {
        test_bit_writer();
        test_bit_reader();
        test_region_stats();
        return 0;
    }

    const char *input     = argv[1];
    int         threshold = 25;
    int         min_size  = 2;
    const char *outdir    = "out";
    const char *webdir    = NULL;
    int         sweep     = 0;

    for (int i = 2; i < argc; i++) {
        if      (strcmp(argv[i], "--threshold") == 0 && i + 1 < argc)
            threshold = atoi(argv[++i]);
        else if (strcmp(argv[i], "--min-size")  == 0 && i + 1 < argc)
            min_size  = atoi(argv[++i]);
        else if (strcmp(argv[i], "--out")       == 0 && i + 1 < argc)
            outdir    = argv[++i];
        else if (strcmp(argv[i], "--web-out")   == 0 && i + 1 < argc)
            webdir    = argv[++i];
        else if (strcmp(argv[i], "--sweep")     == 0)
            sweep     = 1;
    }

    Image *img = load_image(input);
    if (!img) { fprintf(stderr, "error: could not load %s\n", input); return 1; }

    if (webdir) {
        web_emit(img, min_size, webdir);
        image_free(img);
        return 0;
    }

    if (sweep) {
        int thresholds[] = {0, 10, 25, 50, 100};
        int n = (int)(sizeof(thresholds) / sizeof(thresholds[0]));
        printf("%-7s %-8s %-10s %-12s %s\n",
               "thresh", "leaves", "qt_bytes", "ratio(.qt)", "PSNR(dB)");
        printf("%-7s %-8s %-10s %-12s %s\n",
               "------", "------", "--------", "----------", "--------");
        printf("  (ratio = raw_bytes / qt_bytes — never PNG file size)\n");
        for (int i = 0; i < n; i++)
            run_threshold(img, thresholds[i], min_size, outdir);
    } else {
        /* single-threshold path: also produce recon_fromqt.ppm for gate */
        QTNode *root = build(img, 0, 0, img->width, img->height,
                             threshold, min_size);
        printf("threshold %3d  min-size %d  leaves %d\n",
               threshold, min_size, count_leaves(root));

        Image *out = image_alloc(img->width, img->height);
        reconstruct(root, out);

        char reconpath[512], qtpath[512], frompath[512];
        snprintf(reconpath, sizeof(reconpath), "%s/recon_live.ppm",   outdir);
        snprintf(qtpath,    sizeof(qtpath),    "%s/image.qt",          outdir);
        snprintf(frompath,  sizeof(frompath),  "%s/recon_fromqt.ppm", outdir);

        save_image(reconpath, out);
        /* PNG preview — human-viewable only, NOT the compression metric */
        char pngpath[512];
        snprintf(pngpath, sizeof(pngpath), "%s/reconstructed.png", outdir);
        save_image(pngpath, out);
        printf("saved %s\n", reconpath);
        printf("saved %s  [preview only — not the compression metric]\n", pngpath);

        if (qt_save(qtpath, img, root) == 0) {
            long raw = (long)img->width * img->height * 3;
            long qt  = file_size(qtpath);
            printf("ratio (from .qt bitstream): %.1fx  "
                   "(%ld raw -> %ld qt bytes)\n",
                   compression_ratio(raw, qt), raw, qt);
        }

        int dw, dh;
        QTNode *loaded = qt_load(qtpath, &dw, &dh);
        if (loaded) {
            Image *from_qt = image_alloc(dw, dh);
            reconstruct(loaded, from_qt);
            save_ppm(frompath, from_qt);
            printf("saved %s\n", frompath);
            free_tree(loaded);
            image_free(from_qt);
        }

        free_tree(root);
        image_free(out);
    }

    image_free(img);
    return 0;
}
