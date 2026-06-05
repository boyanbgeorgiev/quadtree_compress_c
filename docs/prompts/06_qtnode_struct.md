# Prompt 06 — Quadtree node structure

**Phase:** 2 (Quadtree) — Step 2.1
**Depends on:** Phase 1 complete (prompt 05 gate passed).
**Goal:** Define the `QTNode` type and the `quadtree.h` / `quadtree.c` pair. No build/reconstruct logic yet — just the type and a node constructor/destructor stub.

## Tasks

1. **`src/quadtree.h`**:
   ```c
   #ifndef QUADTREE_H
   #define QUADTREE_H
   #include "image.h"

   enum { NW = 0, NE = 1, SW = 2, SE = 3 };

   typedef struct QTNode {
       int x, y, w, h;              // region this node covers
       RGB color;                   // average color (leaf value)
       int is_leaf;
       struct QTNode *child[4];     // NW, NE, SW, SE; NULL when leaf
   } QTNode;

   QTNode *qtnode_new(int x, int y, int w, int h);  // zeroed children, is_leaf=0
   void    free_tree(QTNode *node);                 // recursive free (impl in prompt 11)

   #endif
   ```

2. **`src/quadtree.c`**: implement `qtnode_new` (calloc-style, children NULL). Provide a minimal `free_tree` now (recursive free of children then self) — it will be re-verified under Valgrind in prompt 11.

3. Update the `Makefile` only if needed (the `wildcard src/*.c` already picks up new files — confirm it compiles `quadtree.c`).

## Validation

- [ ] `make` — zero warnings, `quadtree.c` is compiled and linked.
- [ ] A quick smoke test in `main.c`: create a node with `qtnode_new`, `free_tree` it, Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase2: QTNode struct + node ctor"
git push
```
