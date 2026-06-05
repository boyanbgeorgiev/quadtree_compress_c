# Prompt 07 — Region statistics (average + error metric)

**Phase:** 2 (Quadtree) — Step 2.2
**Depends on:** prompt 06.
**Goal:** One function that, for a rectangle, returns the average RGB (leaf color) and a homogeneity/error metric. This is where the checkerboard failure mode lives — get the metric right.

## Tasks

1. Add to **`src/quadtree.h`**:
   ```c
   // Computes average color and a per-region error.
   // Returns the error (max over channels); writes the average into *avg.
   double region_stats(const Image *img, int x, int y, int w, int h, RGB *avg);
   ```

2. Implement in **`src/quadtree.c`**:
   - Single pass over the `w*h` pixels in the rectangle.
   - Accumulate per-channel sums → average (round to nearest).
   - **Error metric — use `max - min` per channel (or variance), NOT mean alone.**
     - Track per-channel min and max while summing; error = `max(maxR-minR, maxG-minG, maxB-minB)`.
     - **Why:** a checkerboard has a neutral *average* but huge real contrast. A mean-only "uniformity" check would wrongly merge it into one block. `max-min` catches contrast on any channel.
   - Split decision (used later by `build`): split if the metric on **any** channel exceeds the threshold — `max-min` already collapses that to a single number.

3. Use `img->pixels[y * img->width + x]` indexing; respect the rectangle bounds (do **not** assume `w==h` or power-of-2).

## Validation

Write throwaway unit checks in `main.c` (or a `tests/` snippet) over a tiny hand-built `Image`:

- [ ] **Solid block** (all pixels equal) → error `0`, avg equals that color.
- [ ] **2×2 checkerboard** of black/white → avg ≈ gray **but error == 255** (this is the critical case; if error is small here, the metric is wrong).
- [ ] **Gradient** → error equals the actual channel span.
- [ ] `make` zero warnings, Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase2: region_stats (avg + max-min error metric)"
git push
```
