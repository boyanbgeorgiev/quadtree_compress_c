# Prompt 15 — Deserialize `.qt` back into a tree

**Phase:** 3 (Serialization) — Step 3.2
**Depends on:** prompt 14.
**Goal:** Rebuild the quadtree from the `.qt` file. The subtlety: the bitstream does **not** store rectangles — you must recompute each node's bounds using the **exact same split rule** as `build` (prompt 08).

## Tasks

1. Add to **`src/codec.h`**:
   ```c
   QTNode *qt_load(const char *path, int *out_w, int *out_h);  // NULL on error
   ```

2. Implement in **`src/codec.c`**:
   - Read and verify the **header**: magic tag, `width`, `height` (same byte order as the writer). Reject on mismatch.
   - Recursive rebuild driven by the bitstream **and** the deterministic bounds. **Call the same `split_rect` helper defined in prompt 08** — do not re-derive `hw = w/2` here; that re-derivation is exactly the drift that breaks the round-trip:
     ```
     rebuild(br, x, y, w, h):
         bit = br_get_bit(br)
         node = qtnode_new(x, y, w, h)
         if bit == 0:                      // leaf
             node.is_leaf = 1
             node.color = { get_byte, get_byte, get_byte }
         else:                             // internal
             node.is_leaf = 0
             Rect c[4]; split_rect(x, y, w, h, c)     // SAME helper as build()
             for i in NW,NE,SW,SE:
                 node.child[i] = rebuild(br, c[i].x, c[i].y, c[i].w, c[i].h)
         return node
     ```
   - Start the recursion from the full image: `rebuild(br, 0, 0, width, height)`.
   - **`qt_load` must call `split_rect` and nothing else for bounds.** Because `build` (prompt 08) also calls `split_rect`, encode and decode are now provably the same rule — there is no second copy of the halving to drift. If you instead re-typed `w/2` here, the round-trip gate (prompt 16) is where it would bite, especially on odd dimensions.

3. Update `main.c`: add a decompress path — `qt_load("out/image.qt", &w, &h)` → `reconstruct` into a fresh `Image` → `save_ppm("out/from_qt.ppm", ...)`.

## Validation

- [ ] `make` zero warnings.
- [ ] `out/from_qt.ppm` is produced and opens; dimensions match the original.
- [ ] Visually matches the live reconstruction from Phase 2.
- [ ] Valgrind clean (free the loaded tree too).

> The strict **byte-identical** proof is the gate in prompt 16.

## Git

```bash
git add -A
git commit -m "phase3: deserialize .qt with deterministic bounds recompute"
git push
```
