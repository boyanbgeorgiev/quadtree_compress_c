# Prompt 14 — Serialize tree to `.qt` bitstream

**Phase:** 3 (Serialization) — Step 3.1 (part 3)
**Depends on:** prompts 12 + 13.
**Goal:** Write the quadtree to a compact `.qt` file. **This file IS the compressed artifact** — the thing that proves the algorithm compresses.

## Tasks

1. Add to **`src/codec.h`**:
   ```c
   int qt_save(const char *path, const Image *img, const QTNode *root);  // 0 ok
   ```

2. Implement in **`src/codec.c`**:
   - **Header** (fixed, at the front, written as raw bytes before the bitstream):
     - A magic tag (e.g. `"QTC1"`, 4 bytes).
     - `width`, `height` as fixed-size integers (e.g. `uint32_t`, define byte order — little-endian is fine, just be consistent with the reader).
   - **Bitstream** (pre-order traversal via `BitWriter`):
     - Internal node → emit bit `1`, then recurse into children **in fixed NW, NE, SW, SE order**.
     - Leaf → emit bit `0`, then 3 bytes (R, G, B) via `bw_put_byte`.
   - `bw_flush` at the end.
   - **Do not serialize each node's rectangle** — bounds are recomputed on read from the same split rule (that's the whole point; storing them would bloat the file).

3. Update `main.c`: after build, `qt_save("out/image.qt", img, root)`. Print the `.qt` file size.

## Validation

- [ ] `make` zero warnings.
- [ ] `out/image.qt` is produced; its size is **much smaller** than `w*h*3` for a non-trivial threshold (e.g. 25). Print both numbers.
- [ ] Header bytes are correct when inspected (`xxd out/image.qt | head` shows the magic + dimensions).
- [ ] Valgrind clean.

> Don't claim a compression ratio yet — first prove the round-trip is lossless (prompt 16), then measure (prompt 17).

## Git

```bash
git add -A
git commit -m "phase3: serialize tree to .qt bitstream"
git push
```
