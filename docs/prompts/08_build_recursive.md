# Prompt 08 — Recursive tree build

**Phase:** 2 (Quadtree) — Step 2.3
**Depends on:** prompts 06 + 07.
**Goal:** Recursively subdivide the image into a quadtree, merging regions whose error is within threshold. **The split rule defined here must be reproduced byte-for-byte in deserialization (Phase 3) — write it deterministically.**

## Tasks

1. **First, define the ONE child-rectangle helper — the single source of truth for the split.** Both `build` (here) and `qt_load` (prompt 15) must compute child bounds *identically*; the only safe way to guarantee that is to share one function instead of writing the math twice. Declare it in **`src/quadtree.h`** so prompt 15 can `#include` and call the *same* code:
   ```c
   // Given a parent rectangle, write the 4 child rectangles in NW,NE,SW,SE
   // order into out[4]. This is THE split rule. build() and qt_load() must
   // both call this and nothing else — do not re-derive the halving anywhere.
   typedef struct { int x, y, w, h; } Rect;
   void split_rect(int x, int y, int w, int h, Rect out[4]);
   ```
   Implement it once in `quadtree.c`:
   ```
   split_rect(x, y, w, h, out):
       hw = w / 2;  hh = h / 2            // right/bottom children take remainder
       out[NW] = { x,      y,      hw,     hh     }
       out[NE] = { x + hw, y,      w - hw, hh     }
       out[SW] = { x,      y + hh, hw,     h - hh }
       out[SE] = { x + hw, y + hh, w - hw, h - hh }
   ```

2. Add to **`src/quadtree.h`** and implement `build`, which calls `split_rect` (never inlines the halving itself):
   ```c
   QTNode *build(const Image *img, int x, int y, int w, int h,
                 int threshold, int min_size);
   ```
   ```
   build(img, x, y, w, h, threshold, min_size):
       err = region_stats(img, x, y, w, h, &avg)
       node = qtnode_new(x, y, w, h); node.color = avg
       if err <= threshold OR w <= min_size OR h <= min_size:
           node.is_leaf = 1
       else:
           Rect c[4]; split_rect(x, y, w, h, c)
           for i in NW,NE,SW,SE:
               node.child[i] = build(img, c[i].x, c[i].y, c[i].w, c[i].h,
                                     threshold, min_size)
           node.is_leaf = 0
       return node
   ```

3. **Critical determinism notes** (document in a comment):
   - Odd dimensions: the **right/bottom** children take the remainder (`w - hw`, `h - hh`). No padding. This lives **only** inside `split_rect`.
   - `split_rect` is the single source of truth; Phase 3's deserializer (prompt 15) calls the same function, so bounds cannot drift between encode and decode.
   - `threshold` = compression knob (higher → smaller/blockier). `min_size` = recursion floor (e.g. 1 or 2) to bound depth.

4. Wire into `main.c` temporarily: load PPM, `build(...)` with hardcoded threshold/min_size, print leaf count (write a small recursive `count_leaves`). `free_tree` after.

## Validation

- [ ] `make` zero warnings.
- [ ] On the test image, **threshold 0** → leaf count is high (near `w*h` for noisy images); **high threshold** → leaf count drops sharply. Print both to confirm the knob works.
- [ ] Build does not crash on a **non-power-of-2** image (e.g. 257×129) — the remainder split must handle it.
- [ ] Valgrind clean (with `free_tree`).

## Git

```bash
git add -A
git commit -m "phase2: recursive quadtree build"
git push
```
