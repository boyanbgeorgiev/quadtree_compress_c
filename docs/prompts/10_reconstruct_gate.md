# Prompt 10 — Reconstruction visual gate

**Phase:** 2 (Quadtree) — Step 2.5
**Depends on:** prompt 09.
**Goal:** Confirm the split logic is actually correct by eye: threshold 0 reproduces (or near-reproduces) the original; raising the threshold makes it visibly blockier. **Do not start Phase 3 until this passes.**

## Tasks

1. Make threshold and min_size **CLI-controllable** (interim flags are fine, full CLI is later):
   ```
   ./quadtree images/test.ppm --threshold <N> --min-size <M> --out out/
   ```
   Even a simple positional/arg parse is acceptable here.

2. Generate a small ladder of reconstructions:
   ```bash
   for T in 0 10 25 50 100; do
     ./quadtree images/test.ppm --threshold $T --min-size 2 --out out/
     mv out/reconstructed.ppm out/recon_t$T.ppm
   done
   ```

## Validation

- [ ] **threshold 0** → `out/recon_t0.ppm` is identical or near-identical to the original (with `min_size`≥1 and a noisy image it may not be pixel-exact, but must be visually indistinguishable).
- [ ] **Increasing threshold** → progressively blockier images. `recon_t100.ppm` should show obvious large flat blocks.
- [ ] If a high threshold does **not** simplify the image, the split logic is wrong — fix before continuing.
- [ ] Leaf count decreases monotonically as threshold rises (print it for each).

## Git

```bash
git add -A
git commit -m "phase2: threshold-controlled reconstruction, visual gate passes"
git push
```

> ✅ The algorithm is visually correct. One more Phase 2 step: prove no memory leaks (prompt 11).
