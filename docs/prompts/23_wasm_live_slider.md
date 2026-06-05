# Prompt 23 — Live canvas + slider (Option B, part 2)

**Phase:** 5 (Web) — Option B (WASM route)
**Depends on:** prompt 22 (`web/quadtree.js` + `.wasm` build).
**Goal:** A live viewer: load an image into a canvas, and as the slider moves, call the WASM `quadtree_process` to rebuild and redraw instantly — any threshold, no pre-rendering.

## Tasks

1. **`web/live.html`** (keep the Option A `index.html` as-is; this is a separate live page):
   - A `<canvas>` for display.
   - A file `<input type="file">` (or a fixed default image) to load a source image.
   - A threshold `<input type="range">` slider + a readout.

2. **`web/live.js`**:
   - Load the WASM module (`quadtree.js` glue).
   - Draw the source image to an offscreen canvas, `getImageData` → RGBA `Uint8ClampedArray`. Keep a **pristine copy** of the original pixels (you reprocess from the original each time, not from the previous result).
   - On slider `input`:
     1. Copy the pristine RGBA into WASM heap memory (`_malloc`, then `HEAPU8.set`).
     2. `ccall('quadtree_process', 'number', [...], [ptr, w, h, threshold, minSize])`.
     3. Read the processed RGBA back from `HEAPU8.subarray`, `putImageData` to the visible canvas.
     4. `_free` the buffer.
   - Show the returned leaf count / a live ratio estimate beside the canvas.
   - Debounce/throttle the slider so dragging stays smooth.

3. **Correctness anchor:** for the same input + threshold, the canvas output must match the C CLI's reconstruction (it's literally the same compiled code). Spot-check one threshold against `out/reconstructed.png`.

## Validation

- [ ] Page loads the WASM module without console errors (serve over HTTP, not `file://`).
- [ ] Loading an image draws it to the canvas.
- [ ] Dragging the slider live-updates the canvas: low threshold ≈ original, high threshold = blocky. Smooth enough to drag.
- [ ] A spot-checked threshold matches the CLI reconstruction (same algorithm, same result).
- [ ] No memory growth runaway on repeated slider drags (every `_malloc` is paired with `_free`).

## Git

```bash
git add -A
git commit -m "phase5B: live in-browser quadtree via WASM + canvas slider"
git push
```

> ✅ **Project complete.** Terminal core (PPM) → `.qt` compression + metrics → PNG previews → static gallery → live WASM slider, all verified gate-by-gate, single source of truth for the algorithm.
