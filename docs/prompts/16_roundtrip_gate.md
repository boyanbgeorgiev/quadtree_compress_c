# Prompt 16 — `.qt` round-trip gate (byte-identical)

**Phase:** 3 (Serialization) — Step 3.3
**Depends on:** prompt 15.
**Goal:** Prove the serializer and the bounds-recomputation agree perfectly. The reconstruction produced from the `.qt` file must be **byte-identical** to the reconstruction produced from the live tree. **Do not start Phase 4 until this passes.**

## Tasks

1. Produce both artifacts from the **same** input + threshold + min_size:
   - **Live:** load → build → reconstruct → `out/recon_live.ppm`.
   - **Via file:** (build →) `qt_save` → `qt_load` → reconstruct → `out/recon_fromqt.ppm`.

2. Compare:
   ```bash
   cmp out/recon_live.ppm out/recon_fromqt.ppm && echo "ROUND-TRIP IDENTICAL ✅"
   ```

3. **If they differ:** the serializer and `qt_load` disagree — almost always a bounds-recomputation mismatch (odd-dimension remainder handling) or a bit-order bug. First confirm that **both** `build` (prompt 08) and `qt_load` (prompt 15) compute child bounds **only** through the shared `split_rect` helper — if either one re-derives `w/2` inline, that's the drift; route it through `split_rect`. Then re-run on an odd-dimensioned image (e.g. 257×129), where remainder bugs surface. If `split_rect` is genuinely the single call site on both sides, the remaining suspect is the bit-writer/reader order (prompts 12–13).

4. (Recommended) Script this as `make roundtrip-qt` or `scripts/roundtrip_qt.sh` and run it across several thresholds (0, 25, 100) and at least one non-power-of-2 image.

## Validation

- [ ] `cmp` reports **no differences** for thresholds 0, 25, 100.
- [ ] Passes on a **non-power-of-2** image.
- [ ] Check is scripted/repeatable.
- [ ] Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase3: .qt round-trip byte-identical gate passes"
git push
```

> ✅ The compression pipeline is provably lossless end-to-end. Next: measure it (prompt 17).
