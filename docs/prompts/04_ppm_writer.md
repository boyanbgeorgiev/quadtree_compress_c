# Prompt 04 — PPM writer (`save_ppm`)

**Phase:** 1 (PPM I/O) — Step 1.3
**Depends on:** prompt 03 (`load_ppm`).
**Goal:** Write an `Image` back out as a valid binary P6 PPM, byte-for-byte compatible with what `load_ppm` reads.

## Tasks

1. Add to **`src/image.h`**:
   ```c
   int save_ppm(const char *path, const Image *img);  // 0 on success, nonzero on error
   ```

2. Implement `save_ppm` in **`src/image.c`**:
   - Open in **binary** mode (`"wb"`).
   - Write the header exactly: `P6\n<width> <height>\n255\n` (use `fprintf`).
     - Note: the header separators here must be re-parseable by your reader. Reader skips arbitrary whitespace, so this exact form is safe.
   - `fwrite` exactly `width * height * 3` raw bytes from `pixels`.
   - Check the `fwrite` return count; return nonzero on short write.
   - Close the file. Return 0 on success.

3. Update `main.c` (temporary): `load_ppm(argv[1])` → `save_ppm(argv[2], img)` → free. So `./quadtree in.ppm out.ppm` copies via decode+encode.

## Validation

- [ ] `make` — zero warnings.
- [ ] `./quadtree images/test.ppm out/copy.ppm` runs, exit 0.
- [ ] `out/copy.ppm` opens in an image viewer and looks identical to the input.
- [ ] Valgrind clean.

> The **byte-identical** check is intentionally its own prompt (05) because it's the critical Phase 1 gate. Here, only confirm the writer produces an openable image.

## Git

```bash
git add -A
git commit -m "phase1: ppm writer"
git push
```
