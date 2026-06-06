#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#  define WASM_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#  define WASM_EXPORT  /* nothing when compiling natively */
#endif
#include "image.h"
#include "quadtree.h"

/* Entry point called from JavaScript.
   JS allocates an RGBA buffer (w*h*4 bytes, canvas getImageData layout),
   fills it with the ORIGINAL image pixels, and passes a pointer into WASM
   heap memory. This function overwrites that same buffer with the
   reconstructed image and returns the leaf count for the stats readout.

   Only a pointer and four ints cross the JS<->WASM boundary — no struct
   marshalling. quadtree.c and image.c are compiled unchanged; this file
   is pure glue. */
WASM_EXPORT
int quadtree_process(unsigned char *rgba, int w, int h,
                     int threshold, int min_size) {
    /* RGBA -> RGB: drop alpha, copy into Image */
    Image *img = image_alloc(w, h);
    if (!img) return -1;
    for (int i = 0; i < w * h; i++) {
        img->pixels[i].r = rgba[i * 4 + 0];
        img->pixels[i].g = rgba[i * 4 + 1];
        img->pixels[i].b = rgba[i * 4 + 2];
        /* alpha (rgba[i*4+3]) discarded */
    }

    QTNode *root = build(img, 0, 0, w, h, threshold, min_size);
    Image  *out  = image_alloc(w, h);
    reconstruct(root, out);
    int leaves = count_leaves(root);

    /* RGB -> RGBA: write result back into the same buffer, alpha = 255 */
    for (int i = 0; i < w * h; i++) {
        rgba[i * 4 + 0] = out->pixels[i].r;
        rgba[i * 4 + 1] = out->pixels[i].g;
        rgba[i * 4 + 2] = out->pixels[i].b;
        rgba[i * 4 + 3] = 255;
    }

    free_tree(root);
    image_free(out);
    image_free(img);
    return leaves;
}
