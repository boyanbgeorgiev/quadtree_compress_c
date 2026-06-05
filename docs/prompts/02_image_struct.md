# Prompt 02 — Core data structures (`Image`, `RGB`)

**Phase:** 1 (PPM I/O) — Step 1.1
**Depends on:** prompt 01 (repo + Makefile).
**Goal:** Define the foundational structs and an `image.h` / `image.c` pair that compiles cleanly. No I/O logic yet — just the types and allocation/free helpers.

## Tasks

1. **`src/image.h`** — declare:
   ```c
   #ifndef IMAGE_H
   #define IMAGE_H

   typedef struct { unsigned char r, g, b; } RGB;

   typedef struct {
       int width, height;
       RGB *pixels;             // row-major: pixels[y * width + x]
   } Image;

   Image *image_alloc(int width, int height);  // allocates pixels, zeroed
   void   image_free(Image *img);              // frees pixels then struct

   #endif
   ```

2. **`src/image.c`** — implement `image_alloc` and `image_free`.
   - `image_alloc` returns `NULL` on bad dimensions (`<= 0`) or allocation failure.
   - `image_free` must tolerate `NULL`.

3. **`src/main.c`** — a temporary smoke-test `main` that allocates a 4×4 image, sets one pixel, frees it, and prints "image ok". This is throwaway scaffolding to prove the build links; later prompts replace `main`.

## Validation

- [ ] `make` compiles with **zero warnings** under `-Wall -Wextra`.
- [ ] `./quadtree` prints `image ok` and exits 0.
- [ ] Run under Valgrind: `valgrind --leak-check=full --error-exitcode=1 ./quadtree` — **no leaks, exit 0.** (Install valgrind if missing.)

## Git

```bash
git add -A
git commit -m "phase1: Image/RGB structs + alloc/free"
git push
```
