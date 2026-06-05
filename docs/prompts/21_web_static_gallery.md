# Prompt 21 — Static gallery viewer (Option A)

**Phase:** 5 (Web) — Option A, part 2
**Depends on:** prompt 20 (assets + stats.json emitted).
**Goal:** A single `index.html` + a few lines of JS: a slider that selects which pre-rendered PNG to show, with that threshold's stats printed beside it. **No computation in the browser** — it can't desync from the C core because it only displays.

## Tasks

1. **`web/index.html`** — minimal page:
   - An `<img>` for the current reconstruction (and optionally the original side-by-side).
   - A range `<input type="range">` slider.
   - A stats panel (`<div>`/`<table>`) showing threshold, leaf count, qt_bytes, ratio, PSNR.

2. **`web/app.js`**:
   - `fetch('stats.json')` (or the relative path to `out/web/stats.json`) → parse the `entries` array.
   - Set the slider's range to the **index** into `entries` (0..N-1), not raw threshold values — that way only pre-rendered thresholds are selectable.
   - On `input`, swap `<img src>` to `entries[i].file` and update the stats panel text.
   - Render `null` PSNR as `∞`.

3. **Pathing:** decide how the page finds the assets. Simplest: copy/symlink `out/web/*` next to `index.html`, or have the C program write directly into `web/assets/`. Document the layout so `index.html` + assets can be dropped on any static host as a unit.

4. Add a one-line "how to view" note to `README.md`: `python3 -m http.server` from the gallery dir, open `localhost:8000` (file:// won't allow `fetch` of `stats.json` in some browsers).

## Validation

- [ ] Serve the gallery (`python3 -m http.server` in the right dir) and open it in a browser.
- [ ] Moving the slider swaps between the pre-rendered PNGs and updates the stats panel correctly.
- [ ] The stats shown match `stats.json` and the terminal sweep.
- [ ] Works as a self-contained folder (no backend, no build step).

## Git

```bash
git add -A
git commit -m "phase5A: static gallery viewer (slider swaps pre-rendered PNGs)"
git push
```

> ✅ **Option A shipped** — a fully shareable demonstration. Prompts 22–23 add the optional *live* slider via WASM. Stop here if a live recompute isn't required.
