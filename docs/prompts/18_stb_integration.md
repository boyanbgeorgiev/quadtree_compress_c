# Prompt 18 — Add stb, abstract image I/O

**Phase:** 4 (PNG) — Steps 4.1 + 4.2
**Depends on:** Phase 3 complete (prompt 17). **Do not start before the `.qt` round-trip and sweep pass.**
**Goal:** Add PNG/JPEG support via stb single-header libraries, behind a unified `load_image` / `save_image` that dispatches on file extension. The PPM path must keep working unchanged.

## Tasks

1. **Vendor the two stb headers** into `src/vendor/`. They are single-file public-domain libraries from `github.com/nothings/stb` — grab the raw files `stb_image.h` and `stb_image_write.h`, e.g.:
   ```bash
   mkdir -p src/vendor
   curl -L -o src/vendor/stb_image.h \
     https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
   curl -L -o src/vendor/stb_image_write.h \
     https://raw.githubusercontent.com/nothings/stb/master/stb_image_write.h
   ```
   Commit them (they're header-only, ~a few hundred KB total). They have **no** build-system requirements.

2. **Create exactly one translation unit** that compiles the implementations — `src/stb_impl.c`, and **nowhere else** define these macros (a second definition = duplicate-symbol link errors):
   ```c
   #define STB_IMAGE_IMPLEMENTATION
   #define STB_IMAGE_WRITE_IMPLEMENTATION
   #include "vendor/stb_image.h"
   #include "vendor/stb_image_write.h"
   ```
   Everywhere else, `#include` the headers **without** the macros to get just the declarations.

3. **Abstract I/O** in `src/image.h` / `src/image.c`, dispatching on the file extension:
   ```c
   Image *load_image(const char *path);             // .ppm -> load_ppm, else stb
   int    save_image(const char *path, const Image *img);  // .ppm -> save_ppm, .png -> stb
   ```
   - `.ppm` → existing `load_ppm` / `save_ppm`, **unchanged** (the Phase 1 gate must still pass).
   - **Load via stb:** force 3 channels so you never branch on alpha —
     ```c
     int w, h, n;
     unsigned char *data = stbi_load(path, &w, &h, &n, 3);  // 3 = force RGB
     // ... copy w*h*3 bytes into image->pixels (already RGB, no conversion) ...
     stbi_image_free(data);   // stb owns this buffer — free with stb, not free()
     ```
     Forcing `3` makes stb drop alpha for you; document that alpha is discarded (acceptable for this viewer). If you ever need to honor alpha, composite over white explicitly — but for now, dropping is the documented choice.
   - **Save via stb:** `stbi_write_png(path, w, h, 3, img->pixels, w * 3)` — 3 channels, stride `w*3` bytes.

3. Update `main.c` to call `load_image` / `save_image` instead of the PPM-specific functions, so the CLI now accepts `.png` inputs and can emit `.png` previews.

## Validation

- [ ] `make` zero warnings (stb may need a warning suppression pragma around its include in `stb_impl.c` — that's acceptable; keep your own code warning-clean).
- [ ] **PPM regression:** the Phase 1 round-trip gate (`cmp`) still passes — PPM path is untouched in behavior.
- [ ] `load_image` on a `.png` produces correct dimensions; build+reconstruct+`save_image` to `.png` yields a viewable result.
- [ ] Mixed: load `.png` → save `.ppm`, and load `.ppm` → save `.png`, both work.
- [ ] Valgrind: note that stb does its own allocation; free stb buffers with `stbi_image_free`. No leaks from your code.

## Git

```bash
git add -A
git commit -m "phase4: stb integration, load_image/save_image abstraction"
git push
```
