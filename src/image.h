#ifndef IMAGE_H
#define IMAGE_H

typedef struct { unsigned char r, g, b; } RGB;

typedef struct {
    int width, height;
    RGB *pixels;             /* row-major: pixels[y * width + x] */
} Image;

Image *image_alloc(int width, int height);  /* allocates pixels, zeroed */
void   image_free(Image *img);              /* frees pixels then struct */

Image *load_ppm(const char *path);          /* NULL on error */
int    save_ppm(const char *path, const Image *img);  /* 0 on success */

#endif
