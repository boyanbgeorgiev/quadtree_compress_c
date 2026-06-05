# Prompt 09 — Reconstruct image from tree

**Phase:** 2 (Quadtree) — Step 2.4
**Depends on:** prompt 08.
**Goal:** Traverse the tree and paint each leaf's rectangle into an output `Image`, then save it as a PPM. This is the visible proof the algorithm works.

## Tasks

1. Add to **`src/quadtree.h`**:
   ```c
   void reconstruct(const QTNode *node, Image *out);  // fills out from tree leaves
   ```

2. Implement in **`src/quadtree.c`**:
   - Recursive traversal.
   - For each **leaf**, fill its entire `(x, y, w, h)` rectangle in `out->pixels` with `node->color`.
   - For internal nodes, recurse into all 4 children.
   - Bounds are taken from the node fields (set during `build`).

3. Update `main.c`: load → build → `image_alloc(w, h)` → `reconstruct` → `save_ppm("out/reconstructed.ppm", out)` → free both image and tree.

## Validation

- [ ] `make` zero warnings.
- [ ] `out/reconstructed.ppm` is produced and opens in a viewer.
- [ ] Sanity: the reconstructed image's dimensions match the input.
- [ ] Valgrind clean.

> The *visual* threshold behavior (0 ≈ original, high = blockier) is the gate in prompt 10.

## Git

```bash
git add -A
git commit -m "phase2: reconstruct tree to image + save"
git push
```
