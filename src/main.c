#include <stdio.h>
#include <assert.h>
#include "image.h"
#include "quadtree.h"

static void test_region_stats(void) {
    /* --- solid block: all pixels (100, 150, 200) --- */
    Image *img = image_alloc(4, 4);
    for (int i = 0; i < 16; i++)
        img->pixels[i] = (RGB){100, 150, 200};
    RGB avg; double err;
    err = region_stats(img, 0, 0, 4, 4, &avg);
    assert(err == 0.0);
    assert(avg.r == 100 && avg.g == 150 && avg.b == 200);
    image_free(img);

    /* --- 2x2 checkerboard: black and white alternating --- */
    img = image_alloc(2, 2);
    img->pixels[0] = (RGB){0,   0,   0  };   /* NW black */
    img->pixels[1] = (RGB){255, 255, 255};   /* NE white */
    img->pixels[2] = (RGB){255, 255, 255};   /* SW white */
    img->pixels[3] = (RGB){0,   0,   0  };   /* SE black */
    err = region_stats(img, 0, 0, 2, 2, &avg);
    assert(err == 255.0);   /* max-min must be 255, not 0 */
    image_free(img);

    /* --- gradient: R goes 0..3 across a 1x4 row --- */
    img = image_alloc(4, 1);
    for (int i = 0; i < 4; i++)
        img->pixels[i] = (RGB){(unsigned char)i, 0, 0};
    err = region_stats(img, 0, 0, 4, 1, &avg);
    assert(err == 3.0);     /* max(3) - min(0) = 3 */
    image_free(img);

    printf("region_stats ok\n");
}

int main(int argc, char *argv[]) {
    if (argc == 3) {
        Image *img = load_ppm(argv[1]);
        if (!img) { fprintf(stderr, "error: could not load %s\n", argv[1]); return 1; }
        if (save_ppm(argv[2], img) != 0) { fprintf(stderr, "error: could not save %s\n", argv[2]); image_free(img); return 1; }
        printf("saved %dx%d -> %s\n", img->width, img->height, argv[2]);
        image_free(img);
        return 0;
    }
    if (argc == 2) {
        Image *img = load_ppm(argv[1]);
        if (!img) { fprintf(stderr, "error: could not load %s\n", argv[1]); return 1; }
        printf("loaded %dx%d\n", img->width, img->height);
        image_free(img);
        return 0;
    }

    test_region_stats();
    return 0;
}
