#include <stdio.h>
#include "image.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        /* smoke-test: alloc, set a pixel, free */
        Image *img = image_alloc(4, 4);
        img->pixels[1 * 4 + 2] = (RGB){255, 0, 128};
        image_free(img);
        printf("image ok\n");
        return 0;
    }

    Image *img = load_ppm(argv[1]);
    if (!img) {
        fprintf(stderr, "error: could not load %s\n", argv[1]);
        return 1;
    }
    printf("loaded %dx%d\n", img->width, img->height);
    image_free(img);
    return 0;
}
