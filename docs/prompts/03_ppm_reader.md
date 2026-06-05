# Prompt 03 — PPM reader (`load_ppm`)

**Phase:** 1 (PPM I/O) — Step 1.2
**Depends on:** prompt 02 (`Image` struct).
**Goal:** Read a binary P6 PPM file into an `Image`. Header parsing is the part that silently corrupts everything downstream, so get it exactly right.

## Tasks

1. Add to **`src/image.h`**:
   ```c
   Image *load_ppm(const char *path);   // NULL on error
   ```

2. **Write the header tokenizer first** — this is where the silent corruption lives. The PPM header is `P6`, then three ASCII integers (width, height, maxval), with **arbitrary** whitespace between any of them and **comment lines** (`#` … newline) allowed anywhere whitespace is. Implement one helper that skips both, then one that reads an integer:

   ```c
   // Consume whitespace (space, \t, \n, \r, \v, \f) AND full comment lines
   // (from '#' to and including the next \n). Leaves f positioned on the
   // next non-whitespace, non-comment byte. Comments can appear between
   // ANY header fields, not just at the top.
   static void skip_ws_and_comments(FILE *f);

   // skip_ws_and_comments, then read one base-10 integer.
   // Returns 0 on success and writes *out; nonzero on EOF/non-digit.
   static int read_header_int(FILE *f, int *out);
   ```

   Reading the three fields then looks like:
   ```c
   if (fgetc(f) != 'P' || fgetc(f) != '6') return NULL;   // magic
   if (read_header_int(f, &width)  != 0) return NULL;
   if (read_header_int(f, &height) != 0) return NULL;
   if (read_header_int(f, &maxval) != 0) return NULL;
   ```

3. **The pixel-data boundary — the #1 byte-offset bug.** After `maxval`'s digits there is **exactly one** whitespace byte, then raw pixel bytes begin *immediately*. Do **not** call `skip_ws_and_comments` here — that would eat a legitimate `0x20`/`0x0A` pixel byte and shift every pixel by one. Consume **one** byte with a single `fgetc(f)` and stop:
   ```c
   fgetc(f);   // consume the single separator after maxval; pixels start now
   ```

4. Then:
   - Require `maxval == 255` (reject others for now; note the limitation in a comment).
   - Reject absurd dimensions (`<= 0`, or `width*height*3` overflowing a `size_t`) before allocating.
   - `image_alloc(width, height)`, then `fread` exactly `(size_t)width * height * 3` bytes into `pixels`.
   - Verify `fread` returned the full element count; on short read, `image_free` and return `NULL`.
   - Open in **binary** mode (`"rb"`) throughout — text mode mangles `\r\n` on some platforms and breaks both the header and the pixels.
   - Close the file. Return the `Image`.

4. Update `main.c`: if given `argv[1]`, `load_ppm` it and print `loaded WxH` (e.g. `loaded 256x256`); free it. Keep it minimal.

## Validation

- [ ] `make` — zero warnings.
- [ ] Create/convert a small test PPM into `images/` (e.g. `magick logo: -resize 256x256 images/test.ppm`, or any P6 file). Document the command used.
- [ ] `./quadtree images/test.ppm` prints the correct `WxH`.
- [ ] Feed it a deliberately **truncated** file and a **non-P6** file — both must fail gracefully (no crash, returns/handles NULL).
- [ ] Valgrind clean on the success path.

## Git

```bash
git add -A
git commit -m "phase1: ppm reader with header parsing"
git push
```

> Do **not** proceed to the writer's gate (prompt 05) assuming the reader is correct — the gate is what proves it. But the reader must at least load the test image with the right dimensions here.
