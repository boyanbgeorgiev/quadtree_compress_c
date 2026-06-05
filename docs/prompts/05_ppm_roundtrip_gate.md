# Prompt 05 — PPM round-trip gate (CRITICAL)

**Phase:** 1 (PPM I/O) — Step 1.4
**Depends on:** prompts 03 + 04.
**Goal:** Prove load→save is lossless at the byte level. This single check eliminates the most common silent bug (misparsed header / wrong byte offset) that corrupts everything downstream. **Do not start Phase 2 until this passes.**

## Tasks

1. No new feature code is required if the writer mirrors the reader. If the gate fails, the bug is in prompt 03 or 04 — fix it here.

2. **The check:** load `images/test.ppm`, immediately save as `out/copy.ppm`, then compare the files byte-for-byte:
   ```bash
   ./quadtree images/test.ppm out/copy.ppm
   cmp images/test.ppm out/copy.ppm && echo "BYTE-IDENTICAL ✅"
   ```

3. **If `cmp` reports a difference:**
   - Common cause: the *input* file's header uses a different whitespace/comment layout than your writer emits, so the header bytes differ even though pixels match. To isolate, regenerate the test image *through your own writer first* (load→save→use that as the canonical input), then round-trip *that*. The pixel region must always match.
   - Inspect the first differing offset (`cmp` prints it). If it's in the header, it's a formatting/parse mismatch; if it's in the pixel region, it's a byte-offset or `fread`/`fwrite` count bug.
   - Add a comment in `image.c` documenting the canonical header form you settled on.

4. (Recommended) Add a `make roundtrip` target or a tiny `scripts/roundtrip.sh` that runs the load→save→`cmp` check, so the gate is repeatable.

## Validation

- [ ] `cmp` reports **no differences** for at least one canonical PPM round-trip.
- [ ] The check is scripted/repeatable.
- [ ] Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase1: byte-identical ppm round-trip gate passes"
git push
```

> ✅ **Phase 1 complete.** The pixel I/O foundation is now trustworthy.
