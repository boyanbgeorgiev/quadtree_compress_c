# Quadtree Image Compression in C — Implementation Plan

**Goal:** Build a lossy image compressor that recursively subdivides an image into quadrants, merging uniform regions into single color blocks. Order is fixed: **terminal-first with PPM → PNG → web interface, in that sequence.**

**Build order rationale:** Each phase produces something you can *see* or *measure*, so bugs surface early and you're never debugging two unknowns at once. The terminal core (Phases 1–3) must be fully correct before PNG (Phase 4), and PNG must work before the web layer (Phase 5), because the web viewer consumes the PNGs the C program produces. Do not start a phase before the previous one is verified.

---

## Phase 0 — Setup & decisions

- **Language/build:** C (C99 or C11). Use a `Makefile` with `-Wall -Wextra -g` during development; add `-O2` later for benchmarking.
- **Input format first:** PPM (P6, binary RGB). No library required.
- **Folder layout:**
  ```
  quadtree/
    src/        # .c / .h files
    images/     # test PPM inputs
    out/        # generated outputs
    Makefile
  ```
- **Test asset:** Create or convert one small image first (e.g. 256×256). Convert any PNG/JPEG to PPM with ImageMagick: `convert in.png out.ppm` (or `magick`), or GIMP "Export As → .ppm (raw)".
- **Assumptions being made** (correct if wrong): you control input format; this is a learning/assignment project; "compression" must be demonstrable as a size ratio, not just a blurry image.

---

## Phase 1 — PPM I/O (the foundation)

**Why first:** If you can't reliably load and re-save pixels, nothing downstream is trustworthy.

### Step 1.1 — Core data structures
```c
typedef struct { unsigned char r, g, b; } RGB;

typedef struct {
    int width, height;
    RGB *pixels;             // row-major: pixels[y * width + x]
} Image;
```

### Step 1.2 — PPM reader
- Read the header: magic number `P6`, then width, height, maxval (expect 255).
- **Gotchas:** skip whitespace/newlines correctly between header fields; skip comment lines beginning with `#`; the pixel data starts after a single whitespace char following maxval.
- `fread` the raw `width * height * 3` bytes into `pixels`.

### Step 1.3 — PPM writer
- Write header `P6\n<w> <h>\n255\n`, then raw bytes.

### Step 1.4 — Verify (CRITICAL gate)
- Load `input.ppm`, immediately write it back as `copy.ppm`.
- The two files must be byte-identical (`diff` / `cmp`). If not, fix before continuing.

---

## Phase 2 — Quadtree build & reconstruction (the algorithm)

### Step 2.1 — Node structure
```c
typedef struct QTNode {
    int x, y, w, h;              // region this node covers
    RGB color;                   // average color (the leaf value)
    int is_leaf;
    struct QTNode *child[4];     // NW, NE, SW, SE; NULL when leaf
} QTNode;
```

### Step 2.2 — Region statistics
Write one function that, for a rectangle `(x, y, w, h)`, returns:
- the **average** RGB (used as the leaf color), and
- an **error/homogeneity metric**.

**Metric choice & trade-off:**
- *Mean absolute deviation* or *max − min per channel*: fast, simple, robust to high-contrast patterns.
- *Variance per channel*: standard, slightly more work.
- **Failure mode of mean-only checks:** a checkerboard has a neutral average but huge real error — using only the average would wrongly call it uniform. Use max−min or variance so contrast is caught.
- Split decision: split if the metric **on any channel** exceeds the threshold.

### Step 2.3 — Recursive build
```
build(img, x, y, w, h, threshold, min_size):
    (avg, err) = region_stats(img, x, y, w, h)
    node = new QTNode with bounds + avg
    if err <= threshold OR w <= min_size OR h <= min_size:
        node.is_leaf = 1
    else:
        hw = w / 2;  hh = h / 2
        // handle odd dimensions: right/bottom children take the remainder
        child[NW] = build(img, x,      y,      hw,     hh)
        child[NE] = build(img, x + hw, y,      w - hw, hh)
        child[SW] = build(img, x,      y + hh, hw,     h - hh)
        child[SE] = build(img, x + hw, y + hh, w - hw, h - hh)
        node.is_leaf = 0
    return node
```
- **`threshold`** = compression knob (higher = smaller/blockier).
- **`min_size`** = stop recursion floor (e.g. 1 or 2) to bound tree depth.
- **Non-power-of-2 images** are handled by the `w - hw` remainder split — no padding needed.

### Step 2.4 — Reconstruction
- Allocate an output `Image`.
- Traverse the tree; for each **leaf**, fill its entire `(x, y, w, h)` rectangle in the output with `node.color`.
- Write the result as `out/reconstructed.ppm`.

### Step 2.5 — Verify (gate)
- Open `reconstructed.ppm` in any viewer.
- threshold = 0 should reproduce the original (or near it); raising the threshold should make it visibly blockier. If a high threshold doesn't simplify the image, the split logic is wrong.

### Step 2.6 — Memory cleanup
- Recursive `free_tree(node)` that frees children then the node.
- Run under **Valgrind** (`valgrind --leak-check=full`). Recursive structures leak silently otherwise.

---

## Phase 3 — Real compression: serialize the tree

**Why:** The reconstructed PPM is *not* compressed (it's the same pixel count). The actual compressed artifact is the serialized tree. This is the part that proves the algorithm compresses.

### Step 3.1 — Bitstream format
Pre-order traversal, emitting:
- `1` bit → internal node (recurse into 4 children)
- `0` bit → leaf, followed by 3 bytes (R, G, B)

Pack bits into bytes (write a small bit-writer: accumulate bits, flush a byte when 8 collected, pad the final byte). Store image width/height in a small header at the front so you can rebuild.

### Step 3.2 — Deserialize
- Bit-reader mirrors the writer.
- Read header (w/h), then recursively rebuild: read a bit; `1` → internal, recurse 4×; `0` → leaf, read 3 bytes.
- **Subtlety:** the bitstream alone doesn't encode each node's *rectangle*. Recompute bounds during deserialization the same way `build` did (start from full image, split deterministically). This is why the split rule must be identical on both sides.

### Step 3.3 — Round-trip verify (gate)
- compress → write `.qt` file → decompress → reconstruct.
- The reconstruction from the `.qt` file must be **byte-identical** to the reconstruction from the live tree (Step 2.4). If not, the serializer and the bounds-recomputation disagree.

### Step 3.4 — Measure
- Report **compression ratio** = `(w*h*3) / size_of(.qt)`.
- Report **distortion**: MSE or PSNR between original and reconstruction.
- Run a **threshold sweep** (e.g. 0, 10, 25, 50, 100): for each, output the reconstructed image + a row in a stats table (threshold, leaf count, ratio, PSNR). This sweep *is* your strongest demonstration and needs no GUI.

---

## Phase 4 — Upgrade to PNG (only after Phases 1–3 work)

**Why now:** Writing a PNG codec by hand (zlib + scanline filters + chunks + CRC) is a separate project. Don't do it. Use a single-header library.

### Step 4.1 — Add stb single-header libs
- `stb_image.h` (load PNG/JPEG/etc.) and `stb_image_write.h` (save PNG). Public domain, drop-in, no build system changes.
- In **one** `.c` file: `#define STB_IMAGE_IMPLEMENTATION` before including; same for the writer.

### Step 4.2 — Abstract I/O behind two functions
```c
Image load_image(const char *path);   // dispatch on extension: .ppm vs others
void  save_image(const char *path, const Image *img);
```
- Keep PPM path as-is; route other extensions through stb.
- stb gives you RGBA or RGB — convert to your `RGB` struct on load (drop or handle alpha explicitly).

### Step 4.3 — Critical caveat (measurement integrity)
- PNG is **itself a lossless compressor**. If you save quadtree output as PNG and report its file size as your compression result, you're measuring PNG's zlib, **not** your quadtree. 
- Rule: **measure compression only via your `.qt` bitstream (Phase 3).** Use PNG strictly as a human-viewable preview of the reconstruction. Never quote PNG file size as your algorithm's ratio.

---

## Phase 5 — Web interface (LAST — only after PNG works)

**Chosen path:** terminal-first (Phases 1–3, PPM) → PNG (Phase 4) → **web** (this phase). No native GUI (GTK/SDL/raylib). The web version is the deliverable interactive layer and it sits on top of a *finished, verified* C core — it must not change the algorithm.

There are two ways to build the web layer. Pick based on how interactive it needs to be.

### Option A — Static gallery (simplest, do this first)
**Idea:** the C program does all the work offline; the web page is just a viewer.
- Run the threshold sweep (Step 3.4); have the C program emit one PNG reconstruction per threshold into `out/web/` (e.g. `t0.png`, `t10.png`, `t25.png`, …), plus a small `stats.json` (threshold, leaf count, ratio, PSNR per entry).
- Write a single `index.html` + a few lines of JS: a slider whose value selects which pre-rendered PNG to show, with the stats for that threshold printed beside it. The slider just swaps `<img src>` — no computation in the browser.
- **Pros:** zero new logic, fully shareable (drop the folder on any static host), can't desync from the C core because the browser does nothing but display.
- **Cons:** only the thresholds you pre-rendered are viewable; not "live."

### Option B — Live in-browser recompute (if true interactivity is required)
**Idea:** port the quadtree to run client-side so any threshold rebuilds instantly.
- Two sub-routes:
  - **Reimplement the quadtree in JavaScript** against the HTML5 Canvas `getImageData` pixel array. Same algorithm, ~100 lines, no build chain. Easiest if you accept maintaining the logic twice.
  - **Compile the existing C to WebAssembly** with Emscripten (`emcc`), call it from JS, draw the returned buffer to a canvas. Reuses your exact C code — *single source of truth* — but adds a toolchain and the JS↔WASM memory-passing learning curve.
- A slider drives `threshold`; on change, rebuild and redraw the canvas.
- **Pros:** genuinely live, any threshold, looks the most impressive.
- **Cons:** JS route = duplicated algorithm (two places to keep correct, a classic drift/contradiction trap); WASM route = build complexity. Either is more work than Option A.

**Recommendation:** ship **Option A first** — it's done in an hour and demonstrates everything. Add **Option B (WASM route, to avoid duplicating the algorithm)** only if you specifically want a live slider. Avoid the JS-reimplementation route unless WASM proves painful, because two copies of the split logic *will* eventually disagree and reintroduce the exact bounds-mismatch bug Phase 3 warns about.

**Failure mode to watch:** trying to have the browser open your `.qt` bitstream directly. Possible, but it means re-implementing the deserializer + bounds recomputation in JS/WASM — only worth it if "decompress the file in the browser" is itself a requirement. For a viewer, rendering PNGs (Option A) or recomputing from the source image (Option B) is simpler.

---

## Phase ordering checklist

- [ ] **P1** PPM load → save → byte-identical copy
- [ ] **P2** Build tree → reconstruct → visibly blockier at high threshold → no leaks (Valgrind)
- [ ] **P3** Serialize → deserialize → byte-identical round-trip → ratio + PSNR + threshold sweep table
- [ ] **P4** Swap I/O to stb for PNG, PPM path still works, compression still measured via `.qt`
- [ ] **P5** Web viewer — Option A static gallery first (slider swaps pre-rendered PNGs + stats.json); Option B live recompute (WASM) only if a live slider is required

**Strict ordering:** P1→P2→P3 (terminal, PPM) must all pass their gates, then P4 (PNG), then P5 (web) last. Do not start the web layer until PNG output works, because the web viewer consumes the PNGs the C core produces.

---

## Suggested file breakdown

```
src/
  image.h / image.c      // Image struct, load/save (PPM first, stb later)
  quadtree.h / quadtree.c// QTNode, region_stats, build, reconstruct, free_tree
  codec.h / codec.c      // bit-writer/reader, serialize, deserialize
  metrics.h / metrics.c  // MSE, PSNR, ratio
  main.c                 // CLI: input, threshold, min_size, outputs, sweep mode
web/                     // Phase 5, added last
  index.html             // slider + viewer
  app.js                 // Option A: swap PNGs by threshold (reads stats.json)
                         // Option B: call WASM / recompute on canvas
  out/web/               // C-emitted PNGs + stats.json (Option A)
```

**CLI shape:**
```
./quadtree input.ppm --threshold 25 --min-size 2 --out out/
```
emits the reconstruction, the `.qt` file, and prints ratio + PSNR.

---

## Recommended next action

Start Phase 1 only. Get the PPM load→save→`cmp`-identical gate passing before writing a single line of quadtree code. That one check eliminates the most common silent bug (misparsed header / byte offset) that would otherwise corrupt everything downstream and waste hours.



Phase	Prompts	Key gates
0 Setup	01	push succeeds
1 PPM I/O	02–05	byte-identical round-trip (05)
2 Quadtree	06–11	visual blockiness (10), Valgrind leak-free (11)
3 .qt compression	12–17	.qt round-trip byte-identical (16), sweep table (17)
4 PNG	18–19	measurement integrity — ratio only from .qt (19)
5A static gallery	20–21	valid stats.json, slider swaps PNGs
5B WASM live slider	22–23	single-source-of-truth, live recompute