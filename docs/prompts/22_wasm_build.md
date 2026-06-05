# Prompt 22 — Compile the C core to WebAssembly (Option B, part 1)

**Phase:** 5 (Web) — Option B (WASM route)
**Depends on:** Option A working (prompt 21) **and** Phases 1–4 verified. **Optional** — only do this if a *live* slider (any threshold, recomputed in-browser) is required.
**Why WASM, not a JS reimplementation:** reusing the exact C code keeps a **single source of truth**. A second copy of the split logic in JS would eventually drift and reintroduce the bounds-mismatch bug Phase 3 warns about.

## Tasks

1. **Install Emscripten** (`emcc`). Document the version used.

2. **Define a clean WASM entry point** in C (e.g. `src/wasm_api.c`) — one flat function that operates **in place on the RGBA buffer JS already has**, so the only thing crossing the boundary is a pointer + ints (no struct marshalling):
   ```c
   #include <emscripten.h>
   #include "image.h"
   #include "quadtree.h"

   // JS allocates `rgba` (w*h*4 bytes, canvas getImageData layout), fills it
   // with the ORIGINAL image, and passes the pointer. We build the quadtree,
   // reconstruct, and overwrite the SAME buffer with the result. Returns the
   // leaf count (for a live stats readout). EMSCRIPTEN_KEEPALIVE stops the
   // optimizer from dropping the symbol.
   EMSCRIPTEN_KEEPALIVE
   int quadtree_process(unsigned char *rgba, int w, int h,
                        int threshold, int min_size);
   ```
   Implementation outline (the only new code; everything else is reused):
   ```
   quadtree_process(rgba, w, h, threshold, min_size):
       img = image_alloc(w, h)
       for each pixel i in 0..w*h-1:           // RGBA -> RGB, drop alpha
           img.pixels[i] = { rgba[4i], rgba[4i+1], rgba[4i+2] }
       root = build(img, 0, 0, w, h, threshold, min_size)   // EXISTING code
       out = image_alloc(w, h)
       reconstruct(root, out)                                // EXISTING code
       leaves = count_leaves(root)
       for each pixel i:                       // RGB -> RGBA, alpha = 255
           rgba[4i+0]=out.pixels[i].r; rgba[4i+1]=out.pixels[i].g
           rgba[4i+2]=out.pixels[i].b; rgba[4i+3]=255
       free_tree(root); image_free(img); image_free(out)
       return leaves
   ```
   - **Reuse `quadtree.c` unchanged** — `wasm_api.c` is pure glue. Forking the algorithm here is exactly the drift trap; the whole reason to use WASM over a JS rewrite is one source of truth.
   - JS needs `_malloc`/`_free` to allocate the shared `rgba` buffer — these come from Emscripten automatically; you just export them (next step).

3. **Build with emcc** — add a `Makefile` target, e.g.:
   ```make
   wasm:
   	emcc src/wasm_api.c src/quadtree.c src/image.c \
   	  -O2 -o web/quadtree.js \
   	  -s EXPORTED_FUNCTIONS='["_quadtree_process","_malloc","_free"]' \
   	  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","HEAPU8"]' \
   	  -s ALLOW_MEMORY_GROWTH=1
   ```
   - Exclude PPM `main`/CLI-only code from the WASM build (compile only what the entry point needs). The PPM/stb file I/O is irrelevant in the browser.

## Validation

- [ ] `make wasm` produces `web/quadtree.js` + `web/quadtree.wasm` with no errors.
- [ ] The native build (`make`) **still works** — WASM is additive, the CLI is unaffected.
- [ ] A tiny smoke test in Node or a scratch HTML page: `cwrap('quadtree_process', ...)`, hand it a small buffer, confirm it returns a plausible leaf count without crashing.

## Git

```bash
git add -A
git commit -m "phase5B: compile quadtree core to WASM (single source of truth)"
git push
```

> Note: `.gitignore` ignores `*.wasm`. The `.wasm` is a build artifact — keep it ignored and rebuild with `make wasm`, or force-add it if you want the live demo to work straight from the repo without a build step.
