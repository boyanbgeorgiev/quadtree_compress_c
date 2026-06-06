#include <stdlib.h>
#include "quadtree.h"

double region_stats(const Image *img, int x, int y, int w, int h, RGB *avg) {
    long sumR = 0, sumG = 0, sumB = 0;
    int minR = 255, minG = 255, minB = 255;
    int maxR = 0,   maxG = 0,   maxB = 0;

    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            RGB p = img->pixels[row * img->width + col];
            sumR += p.r; sumG += p.g; sumB += p.b;
            if (p.r < minR) minR = p.r;
            if (p.g < minG) minG = p.g;
            if (p.b < minB) minB = p.b;
            if (p.r > maxR) maxR = p.r;
            if (p.g > maxG) maxG = p.g;
            if (p.b > maxB) maxB = p.b;
        }
    }

    long n = (long)w * h;
    avg->r = (unsigned char)((sumR + n / 2) / n);
    avg->g = (unsigned char)((sumG + n / 2) / n);
    avg->b = (unsigned char)((sumB + n / 2) / n);

    int errR = maxR - minR;
    int errG = maxG - minG;
    int errB = maxB - minB;
    int err  = errR > errG ? errR : errG;
    err = err  > errB ? err  : errB;
    return (double)err;
}

/* THE single source of truth for how a rectangle is divided into four
   children. build() and qt_load() must both call this — never re-derive
   the halving inline, or the two sides can silently drift on odd dimensions. */
void split_rect(int x, int y, int w, int h, Rect out[4]) {
    int hw = w / 2;
    int hh = h / 2;
    out[NW] = (Rect){ x,      y,      hw,     hh     };
    out[NE] = (Rect){ x + hw, y,      w - hw, hh     };
    out[SW] = (Rect){ x,      y + hh, hw,     h - hh };
    out[SE] = (Rect){ x + hw, y + hh, w - hw, h - hh };
}

QTNode *qtnode_new(int x, int y, int w, int h) {
    QTNode *n = calloc(1, sizeof(QTNode));
    if (!n)
        return NULL;
    n->x = x; n->y = y; n->w = w; n->h = h;
    /* children are NULL and is_leaf is 0 from calloc */
    return n;
}

QTNode *build(const Image *img, int x, int y, int w, int h,
              int threshold, int min_size) {
    RGB avg;
    double err = region_stats(img, x, y, w, h, &avg);
    QTNode *node = qtnode_new(x, y, w, h);
    node->color = avg;

    if (err <= (double)threshold || w <= min_size || h <= min_size) {
        node->is_leaf = 1;
    } else {
        Rect c[4];
        split_rect(x, y, w, h, c);
        for (int i = 0; i < 4; i++)
            node->child[i] = build(img, c[i].x, c[i].y, c[i].w, c[i].h,
                                   threshold, min_size);
        node->is_leaf = 0;
    }
    return node;
}

int count_leaves(const QTNode *node) {
    if (!node)      return 0;
    if (node->is_leaf) return 1;
    int n = 0;
    for (int i = 0; i < 4; i++)
        n += count_leaves(node->child[i]);
    return n;
}

void reconstruct(const QTNode *node, Image *out) {
    if (!node)
        return;
    if (node->is_leaf) {
        for (int row = node->y; row < node->y + node->h; row++)
            for (int col = node->x; col < node->x + node->w; col++)
                out->pixels[row * out->width + col] = node->color;
        return;
    }
    for (int i = 0; i < 4; i++)
        reconstruct(node->child[i], out);
}

void free_tree(QTNode *node) {
    if (!node)
        return;
    for (int i = 0; i < 4; i++)
        free_tree(node->child[i]);
    free(node);
}
