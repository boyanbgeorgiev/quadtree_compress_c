#include <math.h>
#include "metrics.h"

double mse(const Image *a, const Image *b) {
    long n = (long)a->width * a->height;
    double sum = 0.0;
    for (long i = 0; i < n; i++) {
        double dr = (double)a->pixels[i].r - b->pixels[i].r;
        double dg = (double)a->pixels[i].g - b->pixels[i].g;
        double db = (double)a->pixels[i].b - b->pixels[i].b;
        sum += dr*dr + dg*dg + db*db;
    }
    /* divide by n*3: mean over all samples (pixels × channels) */
    return sum / ((double)n * 3.0);
}

double psnr(double mse_value) {
    if (mse_value == 0.0)
        return INFINITY;
    return 10.0 * log10((255.0 * 255.0) / mse_value);
}

double compression_ratio(long raw_bytes, long qt_bytes) {
    return (double)raw_bytes / (double)qt_bytes;
}
