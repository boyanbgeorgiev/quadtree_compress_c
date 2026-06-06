CC      = cc
CFLAGS  = -Wall -Wextra -g -std=c11
LDFLAGS = -lm
SRC     = $(wildcard src/*.c)
BIN     = quadtree

$(BIN): $(SRC)
	$(CC) $(CFLAGS) -o $(BIN) $(SRC) $(LDFLAGS)

roundtrip: $(BIN)
	./$(BIN) images/test.ppm out/copy.ppm
	cmp images/test.ppm out/copy.ppm && echo "BYTE-IDENTICAL ✅"

wasm:
	emcc src/wasm_api.c src/quadtree.c src/image.c \
	  -O2 -o out/web/quadtree.js \
	  -s EXPORTED_FUNCTIONS='["_quadtree_process","_malloc","_free"]' \
	  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","HEAPU8"]' \
	  -s ALLOW_MEMORY_GROWTH=1
	@echo "WASM build complete: out/web/quadtree.js + out/web/quadtree.wasm"

roundtrip-qt: $(BIN)
	@echo "--- threshold 0  (256x192) ---"
	./$(BIN) images/test.ppm --threshold 0   --min-size 2 --out out/
	cmp out/recon_live.ppm out/recon_fromqt.ppm && echo "t=0   IDENTICAL ✅"
	@echo "--- threshold 25 (256x192) ---"
	./$(BIN) images/test.ppm --threshold 25  --min-size 2 --out out/
	cmp out/recon_live.ppm out/recon_fromqt.ppm && echo "t=25  IDENTICAL ✅"
	@echo "--- threshold 100 (256x192) ---"
	./$(BIN) images/test.ppm --threshold 100 --min-size 2 --out out/
	cmp out/recon_live.ppm out/recon_fromqt.ppm && echo "t=100 IDENTICAL ✅"
	@echo "--- threshold 25 (257x129, odd dimensions) ---"
	./$(BIN) images/test_odd.ppm --threshold 25 --min-size 2 --out out/
	cmp out/recon_live.ppm out/recon_fromqt.ppm && echo "odd   IDENTICAL ✅"

clean:
	rm -f $(BIN) src/*.o

.PHONY: clean roundtrip roundtrip-qt wasm
