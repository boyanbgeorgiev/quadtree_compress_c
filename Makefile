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
