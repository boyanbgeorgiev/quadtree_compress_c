#include <stdio.h>
#include "image.h"
#include "quadtree.h"

int main(int argc, char *argv[]) {
    if (argc == 3) {
        Image *img = load_ppm(argv[1]);
        if (!img) {
            fprintf(stderr, "error: could not load %s\n", argv[1]);
            return 1;
        }
        if (save_ppm(argv[2], img) != 0) {
            fprintf(stderr, "error: could not save %s\n", argv[2]);
            image_free(img);
            return 1;
        }
        printf("saved %dx%d -> %s\n", img->width, img->height, argv[2]);
        image_free(img);
        return 0;
    }

    if (argc == 2) {
        Image *img = load_ppm(argv[1]);
        if (!img) {
            fprintf(stderr, "error: could not load %s\n", argv[1]);
            return 1;
        }
        printf("loaded %dx%d\n", img->width, img->height);
        image_free(img);
        return 0;
    }

    /* smoke test: qtnode_new + free_tree */
    QTNode *root = qtnode_new(0, 0, 64, 64);
    root->child[NW] = qtnode_new(0, 0, 32, 32);
    root->child[SE] = qtnode_new(32, 32, 32, 32);
    free_tree(root);
    printf("qtnode ok\n");
    return 0;
}
