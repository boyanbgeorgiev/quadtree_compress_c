# Quadtree Image Compression — Prompt Index

This folder contains the implementation broken into small, completable prompts. **Execute them in numeric order.** Each prompt:

1. States exactly what to build (scoped to a single sub-step).
2. Ends with a **Validation** section — concrete checks that must pass before moving on.
3. Ends with a **Git** section — commit and push the verified work.

> **Hard rule:** Do not start a prompt until the previous one's Validation passes and its commit is pushed. The whole point of the phase ordering is that each chunk is *seen or measured* before the next is built. See [quadtree_compression_plan.md](../quadtree_compression_plan.md) for the full rationale.

## Order of execution

| # | File | What it delivers | Gate |
|---|------|------------------|------|
| 00 | `01_git_init.md` | Init repo, wire to GitHub remote, scaffold folders | `git push` succeeds |
| **Phase 1 — PPM I/O** | | | |
| 02 | `02_image_struct.md` | `Image`/`RGB` structs + skeleton | compiles |
| 03 | `03_ppm_reader.md` | `load_ppm` | reads header + pixels |
| 04 | `04_ppm_writer.md` | `save_ppm` | writes valid P6 |
| 05 | `05_ppm_roundtrip_gate.md` | load→save→`cmp` byte-identical | **CRITICAL gate** |
| **Phase 2 — Quadtree** | | | |
| 06 | `06_qtnode_struct.md` | `QTNode` struct | compiles |
| 07 | `07_region_stats.md` | average + error metric | unit-checked |
| 08 | `08_build_recursive.md` | recursive `build` | tree built |
| 09 | `09_reconstruct.md` | tree → `Image` → PPM | image emitted |
| 10 | `10_reconstruct_gate.md` | threshold 0 ≈ original, high = blockier | **visual gate** |
| 11 | `11_free_tree_valgrind.md` | `free_tree` + Valgrind clean | **no leaks** |
| **Phase 3 — Serialization (real compression)** | | | |
| 12 | `12_bit_writer.md` | bit-writer | unit-checked |
| 13 | `13_bit_reader.md` | bit-reader | mirrors writer |
| 14 | `14_serialize.md` | tree → `.qt` bitstream | file emitted |
| 15 | `15_deserialize.md` | `.qt` → tree (recompute bounds) | tree rebuilt |
| 16 | `16_roundtrip_gate.md` | `.qt` reconstruction == live reconstruction | **byte-identical gate** |
| 17 | `17_metrics_sweep.md` | MSE/PSNR/ratio + threshold sweep table | stats table |
| **Phase 4 — PNG** | | | |
| 18 | `18_stb_integration.md` | add stb headers, abstract `load_image`/`save_image` | PPM still works |
| 19 | `19_png_preview_gate.md` | PNG preview output, ratio still from `.qt` | **measurement integrity gate** |
| **Phase 5 — Web** | | | |
| 20 | `20_web_emit_assets.md` | C emits `out/web/*.png` + `stats.json` | assets emitted |
| 21 | `21_web_static_gallery.md` | Option A: `index.html` slider viewer | gallery works |
| 22 | `22_wasm_build.md` | Option B: compile core to WASM (`emcc`) | `.wasm` builds |
| 23 | `23_wasm_live_slider.md` | Option B: live canvas + slider | live recompute |

## Conventions used by every prompt

- **Build flags (dev):** `-Wall -Wextra -g -std=c11`. Treat warnings as bugs.
- **Repo layout:** `src/`, `images/`, `out/`, `web/`, `Makefile` (created in prompt 01).
- **CLI shape (target):** `./quadtree input.ppm --threshold 25 --min-size 2 --out out/`
- **Compression is measured ONLY via the `.qt` bitstream**, never PNG file size.
- **Commit message style:** `phase<N>: <what>` (e.g. `phase1: ppm reader`).
