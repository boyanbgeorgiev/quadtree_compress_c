#ifndef METRICS_H
#define METRICS_H
#include "image.h"

double mse(const Image *a, const Image *b);          /* mean squared error, all channels */
double psnr(double mse_value);                        /* 10*log10(255^2/mse); INFINITY if mse==0 */
double compression_ratio(long raw_bytes, long qt_bytes); /* raw / qt */

#endif
