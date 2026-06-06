/* Single translation unit that compiles the stb implementations.
   These macros must be defined in EXACTLY ONE .c file — a second definition
   anywhere else causes duplicate-symbol link errors. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "vendor/stb_image.h"
#include "vendor/stb_image_write.h"
#pragma GCC diagnostic pop
