# Prompt 01 — Initialize the repository

**Phase:** 0 (Setup)
**Depends on:** nothing — this is the first prompt.
**Goal:** Turn the project directory into a git repo wired to the GitHub remote, with the folder scaffold and a working (empty) Makefile in place.

## Context

The project root is the directory containing `docs/`. The remote already exists at:

```
https://github.com/boyanbgeorgiev/quadtree_compress_c.git
```

## Tasks

1. **Init git** in the project root (the folder that holds `docs/`). If it is already a repo, skip `git init` and just verify.

2. **Add the remote** named `origin` pointing at the URL above. If `origin` already exists with a different URL, update it with `git remote set-url`.

3. **Create the folder scaffold:**
   ```
   src/        # .c / .h files
   images/     # test PPM inputs
   out/        # generated outputs
   web/        # Phase 5, populated later
   ```
   Add a `.gitkeep` to `images/`, `out/`, and `web/` so empty dirs are tracked.

4. **Create a `.gitignore`** ignoring build artifacts:
   ```
   *.o
   *.out
   quadtree
   out/*
   !out/.gitkeep
   *.ppm
   *.png
   *.qt
   *.wasm
   ```
   (Keep `.gitkeep` files; ignore generated media and the compiled binary. Test input images go in `images/` — if you want to commit a small test PPM later, force-add it.)

5. **Create a skeleton `Makefile`:**
   ```make
   CC      = cc
   CFLAGS  = -Wall -Wextra -g -std=c11
   LDFLAGS = -lm
   SRC     = $(wildcard src/*.c)
   BIN     = quadtree

   $(BIN): $(SRC)
   	$(CC) $(CFLAGS) -o $(BIN) $(SRC) $(LDFLAGS)

   clean:
   	rm -f $(BIN) src/*.o

   .PHONY: clean
   ```

6. **Create a top-level `README.md`** with a one-paragraph project description and a link to the plan (`docs/quadtree_compression_plan.md`).

7. **Set the default branch to `main`** (`git branch -M main`).

## Validation

- [ ] `git status` runs without error and shows the scaffold files staged/untracked.
- [ ] `git remote -v` shows `origin` → `https://github.com/boyanbgeorgiev/quadtree_compress_c.git` (fetch and push).
- [ ] `make` runs without error **or** fails only because `src/` has no `.c` files yet (acceptable at this stage — note which).
- [ ] The four folders (`src/ images/ out/ web/`) exist.

## Git

```bash
git add -A
git commit -m "phase0: repo scaffold, Makefile, gitignore, remote"
git push -u origin main
```

> If the remote is non-empty (has a README/license from GitHub), `git push` may be rejected. Resolve with `git pull --rebase origin main` then push again. Confirm the push succeeded before starting prompt 02.
