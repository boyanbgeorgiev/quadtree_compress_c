#include <stdio.h>
#include <assert.h>
#include "image.h"
#include "quadtree.h"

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
        test_region_stats();
        return 0;
    }

    int threshold = 25;
    int min_size  = 2;

    Image *img = load_ppm(argv[1]);
    if (!img) { fprintf(stderr, "error: could not load %s\n", argv[1]); return 1; }

    QTNode *root = build(img, 0, 0, img->width, img->height, threshold, min_size);
    printf("threshold %d -> %d leaves\n", threshold, count_leaves(root));

    Image *out = image_alloc(img->width, img->height);
    reconstruct(root, out);
    if (save_ppm("out/reconstructed.ppm", out) != 0)
        fprintf(stderr, "error: could not save reconstruction\n");
    else
        printf("saved out/reconstructed.ppm (%dx%d)\n", out->width, out->height);

    free_tree(root);
    image_free(out);
    image_free(img);
    return 0;
}
