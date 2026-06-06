#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "image.h"
#include "vendor/stb_image.h"
#include "vendor/stb_image_write.h"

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

/* Consume whitespace and comment lines (# ... \n).
   Comments may appear between ANY header fields, not just at the top. */
static void skip_ws_and_comments(FILE *f) {
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '#') {
            /* skip to end of line */
            while ((c = fgetc(f)) != EOF && c != '\n')
                ;
        } else if (!isspace(c)) {
            ungetc(c, f);
            return;
        }
    }
}

/* skip_ws_and_comments, then read one base-10 integer into *out.
   Returns 0 on success, nonzero on EOF or non-digit. */
static int read_header_int(FILE *f, int *out) {
    skip_ws_and_comments(f);
    int c = fgetc(f);
    if (c == EOF || !isdigit(c))
        return -1;
    int val = 0;
    while (c != EOF && isdigit(c)) {
        val = val * 10 + (c - '0');
        c = fgetc(f);
    }
    if (c != EOF)
        ungetc(c, f);
    *out = val;
    return 0;
}

Image *load_ppm(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;

    /* magic number must be exactly P6 */
    if (fgetc(f) != 'P' || fgetc(f) != '6') {
        fclose(f);
        return NULL;
    }

    int width, height, maxval;
    if (read_header_int(f, &width)  != 0 ||
        read_header_int(f, &height) != 0 ||
        read_header_int(f, &maxval) != 0) {
        fclose(f);
        return NULL;
    }

    /* only 8-bit-per-channel PPMs supported */
    if (maxval != 255 || width <= 0 || height <= 0) {
        fclose(f);
        return NULL;
    }

    /* overflow guard: width*height*3 must fit in size_t */
    if ((size_t)width > (size_t)-1 / 3 / (size_t)height) {
        fclose(f);
        return NULL;
    }

    /* exactly one whitespace byte separates maxval from pixel data —
       do NOT call skip_ws_and_comments here; that could eat a pixel byte */
    fgetc(f);

    Image *img = image_alloc(width, height);
    if (!img) {
        fclose(f);
        return NULL;
    }

    size_t npixels = (size_t)width * height;
    if (fread(img->pixels, 3, npixels, f) != npixels) {
        image_free(img);
        fclose(f);
        return NULL;
    }

    fclose(f);
    return img;
}

int save_ppm(const char *path, const Image *img) {
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;

    /* header: P6, then width and height on one line, then maxval, each
       separated by a newline — readable by load_ppm's skip_ws_and_comments */
    if (fprintf(f, "P6\n%d %d\n255\n", img->width, img->height) < 0) {
        fclose(f);
        return -1;
    }

    size_t npixels = (size_t)img->width * img->height;
    if (fwrite(img->pixels, 3, npixels, f) != npixels) {
        fclose(f);
        return -1;
    }

    fclose(f);
    return 0;
}

/* Returns 1 if path ends with suffix (case-sensitive). */
static int has_ext(const char *path, const char *suffix) {
    size_t pl = strlen(path), sl = strlen(suffix);
    return pl >= sl && strcmp(path + pl - sl, suffix) == 0;
}

Image *load_image(const char *path) {
    if (has_ext(path, ".ppm"))
        return load_ppm(path);

    /* stb: force 3 channels — alpha is discarded */
    int w, h, n;
    unsigned char *data = stbi_load(path, &w, &h, &n, 3);
    if (!data)
        return NULL;

    Image *img = image_alloc(w, h);
    if (!img) { stbi_image_free(data); return NULL; }

    memcpy(img->pixels, data, (size_t)w * h * 3);
    stbi_image_free(data);   /* stb owns this buffer — must use stbi_image_free */
    return img;
}

int save_image(const char *path, const Image *img) {
    if (has_ext(path, ".ppm"))
        return save_ppm(path, img);

    /* stb PNG: 3 channels, stride = width * 3 bytes */
    if (stbi_write_png(path, img->width, img->height, 3,
                       img->pixels, img->width * 3) == 0)
        return -1;
    return 0;
}
