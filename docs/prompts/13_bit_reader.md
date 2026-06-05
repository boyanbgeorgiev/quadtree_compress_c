# Prompt 13 — Bit reader

**Phase:** 3 (Serialization) — Step 3.1 (part 2)
**Depends on:** prompt 12.
**Goal:** A bit-reader that exactly mirrors the writer's bit order, so what was written is read back identically.

## Tasks

1. Add to **`src/codec.h`**:
   ```c
   typedef struct {
       FILE *f;
       uint8_t acc;
       int     nbits;   // bits remaining in acc
   } BitReader;

   void    br_init(BitReader *br, FILE *f);
   int     br_get_bit(BitReader *br);    // returns 0/1, or -1 on EOF
   uint8_t br_get_byte(BitReader *br);   // 8 bits, same order as bw_put_byte
   ```

2. **`src/codec.c`** — implement:
   - `br_get_bit`: when `nbits == 0`, `fgetc` a fresh byte into `acc`; extract bits **MSB-first** (matching the writer). Return -1 at true EOF.
   - `br_get_byte`: read 8 bits in the same order the writer emitted them.

## Validation

- [ ] **Writer↔reader symmetry test:** write a known sequence of mixed bits and bytes with `BitWriter`, flush, then read it back with `BitReader` and assert every value matches exactly (including across byte boundaries and after padding).
- [ ] Reading past the meaningful data hits the padding/EOF predictably (deserializer will stop based on tree structure, not EOF — but EOF must not crash).
- [ ] `make` zero warnings, Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase3: bit reader mirroring writer"
git push
```

> If symmetry fails, the bug is a bit-order mismatch between writer and reader — reconcile them now; everything in Phase 3 depends on it.
