# Prompt 20 — Emit web assets (PNGs + stats.json)

**Phase:** 5 (Web) — Option A, part 1
**Depends on:** Phase 4 complete (prompt 19). **The web viewer consumes the PNGs the C core produces — do not start before PNG output works.**
**Goal:** Extend the sweep so the C program emits one PNG reconstruction per threshold plus a machine-readable `stats.json`, into `out/web/`. The web page will be pure display; all real work happens here in C.

## Tasks

1. Add a CLI mode (e.g. `--web-out out/web` combined with `--sweep`) that, for each threshold in the sweep list:
   - builds → reconstructs → saves `out/web/t<threshold>.png` (e.g. `t0.png`, `t10.png`, `t25.png`, `t50.png`, `t100.png`).
   - also save the original as `out/web/original.png` for reference.

2. Emit **`out/web/stats.json`** — an array of objects, one per threshold:
   ```json
   {
     "image": "original.png",
     "width": 256,
     "height": 256,
     "entries": [
       { "threshold": 0,   "file": "t0.png",   "leaves": 62500, "qt_bytes": 180000, "ratio": 1.09,  "psnr": null },
       { "threshold": 25,  "file": "t25.png",  "leaves": 6410,  "qt_bytes": 18600,  "ratio": 10.6,  "psnr": 35.8 }
     ]
   }
   ```
   - Use `null` for infinite PSNR (threshold 0), since JSON has no infinity.
   - Write valid JSON by hand (no library needed) — be careful with trailing commas.
   - `ratio` and `qt_bytes` come from the **`.qt` bitstream**, consistent with prompt 19. The PNGs are previews only.

## Validation

- [ ] `out/web/` contains `original.png` + one PNG per threshold + `stats.json`.
- [ ] `stats.json` is **valid JSON** — verify with `python3 -m json.tool out/web/stats.json` (or `jq . out/web/stats.json`); exit 0.
- [ ] Numbers in `stats.json` match the terminal sweep table from prompt 17.
- [ ] Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase5A: emit per-threshold PNGs + stats.json for web viewer"
git push
```

> Note: the `.gitignore` from prompt 01 ignores `*.png` and `out/*`. For the deployable gallery you may want to commit `out/web/` assets — force-add them (`git add -f out/web/`) or relax the ignore for that path. Decide based on whether you want the gallery shareable straight from the repo.
