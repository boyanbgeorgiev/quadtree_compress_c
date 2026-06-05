#include <stdio.h>
#include "image.h"

int main(void) {
    Image *img = image_alloc(4, 4);
    img->pixels[1 * 4 + 2] = (RGB){255, 0, 128};
    image_free(img);
    printf("image ok\n");
    return 0;
}
