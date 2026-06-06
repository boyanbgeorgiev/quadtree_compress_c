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

clean:
	rm -f $(BIN) src/*.o

.PHONY: clean roundtrip
