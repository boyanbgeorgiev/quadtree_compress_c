#ifndef QUADTREE_H
#define QUADTREE_H
#include "image.h"

enum { NW = 0, NE = 1, SW = 2, SE = 3 };

typedef struct QTNode {
    int x, y, w, h;          /* region this node covers */
    RGB color;                /* average color (leaf value) */
    int is_leaf;
    struct QTNode *child[4];  /* NW, NE, SW, SE; NULL when leaf */
} QTNode;

typedef struct { int x, y, w, h; } Rect;

void    split_rect(int x, int y, int w, int h, Rect out[4]);
QTNode *qtnode_new(int x, int y, int w, int h);
void    free_tree(QTNode *node);

double  region_stats(const Image *img, int x, int y, int w, int h, RGB *avg);

QTNode *build(const Image *img, int x, int y, int w, int h,
              int threshold, int min_size);
int     count_leaves(const QTNode *node);
void    reconstruct(const QTNode *node, Image *out);

#endif
