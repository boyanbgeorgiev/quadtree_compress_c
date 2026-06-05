# Prompt 19 — PNG preview + measurement-integrity gate

**Phase:** 4 (PNG) — Step 4.3
**Depends on:** prompt 18.
**Goal:** Use PNG strictly as a human-viewable preview of the reconstruction, while keeping the reported compression ratio measured **only** from the `.qt` bitstream. This gate protects you from the classic mistake of quoting PNG's zlib as your algorithm's result. **Do not start Phase 5 until this is locked in.**

## Tasks

1. Make the CLI emit a **PNG preview** of the reconstruction (e.g. `out/reconstructed.png`) alongside the `.qt` file.

2. **Audit every place a ratio is printed:**
   - The ratio/PSNR table (prompt 17) must use **`.qt` file size**, never the PNG size.
   - Add an explicit comment/label in the output, e.g. `ratio (from .qt bitstream)`, so it's unambiguous.
   - If you print the PNG file size anywhere, label it clearly as "preview only — not the compression metric."

3. Add a short note to `README.md` stating: *PNG is a lossless compressor itself; its file size reflects zlib, not the quadtree. Compression is measured solely via the `.qt` bitstream.*

## Validation

- [ ] `out/reconstructed.png` is produced and visually matches the PPM reconstruction.
- [ ] **The reported compression ratio is byte-for-byte derived from the `.qt` file**, verified by inspection of the code path. (Quick check: temporarily change PNG compression level — the reported ratio must NOT change.)
- [ ] PPM round-trip gate and `.qt` round-trip gate both still pass (no regression).
- [ ] Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase4: png preview output, ratio still measured via .qt only"
git push
```

> ✅ **Phase 4 complete.** PNG works as a preview; measurement integrity preserved. Now the web layer (Phase 5).
