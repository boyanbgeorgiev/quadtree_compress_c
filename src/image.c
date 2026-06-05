#include <stdlib.h>
#include "image.h"

Image *image_alloc(int width, int height) {
    if (width <= 0 || height <= 0)
        return NULL;
    Image *img = calloc(1, sizeof(Image));
    if (!img)
        return NULL;
    img->pixels = calloc((size_t)width * height, sizeof(RGB));
    if (!img->pixels) {
        free(img);
        return NULL;
    }
    img->width  = width;
    img->height = height;
    return img;
}

void image_free(Image *img) {
    if (!img)
        return;
    free(img->pixels);
    free(img);
}
