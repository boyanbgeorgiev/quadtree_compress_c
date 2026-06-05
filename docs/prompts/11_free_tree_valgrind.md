# Prompt 11 — Tree cleanup + Valgrind gate

**Phase:** 2 (Quadtree) — Step 2.6
**Depends on:** prompt 10.
**Goal:** Make `free_tree` provably correct under Valgrind. Recursive structures leak silently, so this gets its own gate.

## Tasks

1. Finalize **`free_tree`** in `src/quadtree.c`:
   - Recurse into all 4 children first, then free the node.
   - Tolerate `NULL` (leaf children are `NULL`).
   - No double-free: after freeing, do not touch the node.

2. Ensure `main.c` frees **everything** on every path: input image, output image, tree.

## Validation

- [ ] `make` zero warnings.
- [ ] Full run under Valgrind on a real image at a non-trivial threshold:
  ```bash
  valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 \
    ./quadtree images/test.ppm --threshold 25 --min-size 2 --out out/
  ```
  → **"All heap blocks were freed -- no leaks are possible"**, exit 0.
- [ ] Also run threshold 0 (deepest tree, most allocations) under Valgrind — still clean.

## Git

```bash
git add -A
git commit -m "phase2: free_tree verified leak-free under valgrind"
git push
```

> ✅ **Phase 2 complete.** Tree build, reconstruction, visual correctness, and memory safety all verified.
