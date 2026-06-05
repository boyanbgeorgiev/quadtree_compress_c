# Prompt 12 — Bit writer

**Phase:** 3 (Serialization) — Step 3.1 (part 1)
**Depends on:** Phase 2 complete (prompt 11).
**Goal:** A small bit-writer that accumulates individual bits and flushes full bytes. The serializer needs to emit `1` bit (internal) or `0` bit + 3 bytes (leaf), so bit-level packing is required.

## Tasks

1. **`src/codec.h`** — declare a bit-writer:
   ```c
   #ifndef CODEC_H
   #define CODEC_H
   #include <stdio.h>
   #include <stdint.h>
   #include "quadtree.h"

   typedef struct {
       FILE *f;
       uint8_t acc;     // bit accumulator
       int     nbits;   // bits currently in acc (0..7)
   } BitWriter;

   void bw_init(BitWriter *bw, FILE *f);
   void bw_put_bit(BitWriter *bw, int bit);
   void bw_put_byte(BitWriter *bw, uint8_t byte);   // 8 calls to put_bit, or aligned write
   void bw_flush(BitWriter *bw);                    // pad final partial byte with 0s

   #endif
   ```

2. **`src/codec.c`** — implement:
   - `bw_put_bit`: shift `bit` into `acc`; when `nbits` reaches 8, `fputc` the byte and reset.
   - `bw_put_byte`: emit 8 bits MSB-first (consistent with the reader you'll write next).
   - `bw_flush`: if `nbits > 0`, pad remaining bits with `0` and write the byte. **Document the bit order (MSB-first) — the reader must match exactly.**

## Validation

Throwaway unit test in `main.c`:

- [ ] Write a known bit pattern (e.g. `1 0 1 1` then byte `0xAB` then flush) to a temp file; read the raw bytes back and assert they equal the hand-computed expected bytes.
- [ ] Flushing after a non-multiple-of-8 number of bits pads correctly (no out-of-bounds, last byte deterministic).
- [ ] `make` zero warnings, Valgrind clean.

## Git

```bash
git add -A
git commit -m "phase3: bit writer (MSB-first, padded flush)"
git push
```
