# Prompt 17 — Metrics + threshold sweep

**Phase:** 3 (Serialization) — Step 3.4
**Depends on:** prompt 16 (round-trip proven lossless).
**Goal:** Quantify compression and distortion, and run a threshold sweep that produces a stats table. **This sweep is the project's strongest demonstration and needs no GUI.**

## Tasks

1. **`src/metrics.h` / `src/metrics.c`**:
   ```c
   double mse(const Image *a, const Image *b);     // mean squared error over all channels
   double psnr(double mse_value);                  // 10 * log10(255^2 / mse); +INF if mse==0
   double compression_ratio(long raw_bytes, long qt_bytes);  // raw / qt
   ```
   - `raw_bytes = w * h * 3`. `qt_bytes` = size of the `.qt` file on disk.
   - Guard `psnr` against `mse == 0` (return `INFINITY` or a sentinel and print "inf").

2. **Sweep mode** in `main.c` (a `--sweep` flag, or default behavior): for each threshold in a list (e.g. `0, 10, 25, 50, 100`):
   - build → `qt_save` → reconstruct.
   - record: `threshold`, `leaf_count`, `qt_bytes`, `compression_ratio`, `psnr`.
   - print a table row.

   Example output:
   ```
   thresh  leaves   qt_bytes   ratio    PSNR(dB)
   0       62500    180000     1.09     inf
   10      18230    52400      3.76     41.2
   25       6410    18600     10.6      35.8
   50       2110     6240     31.5      30.1
   100       540     1680    117.0      24.4
   ```

3. **Measurement integrity:** ratio is computed from the **`.qt` file size only**. (Phase 4 will add PNG output — never quote PNG size as the ratio.)

## Validation

- [ ] `make` zero warnings, links `-lm` (already in Makefile).
- [ ] The sweep prints a complete table; **ratio increases and PSNR decreases** as threshold rises (the expected trade-off). If ratio doesn't grow with threshold, something is wrong.
- [ ] threshold 0 → PSNR is `inf` (or very high) and ratio ≈ small (≥1).
- [ ] Valgrind clean across the whole sweep.

## Git

```bash
git add -A
git commit -m "phase3: MSE/PSNR/ratio metrics + threshold sweep table"
git push
```

> ✅ **Phase 3 complete.** The terminal core is finished, lossless, and measured. PPM core done — now PNG (Phase 4).
