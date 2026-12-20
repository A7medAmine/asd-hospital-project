CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -O2 -D_POSIX_C_SOURCE=200809L
INCLUDES = -Isrc

SRC = src/main.c src/app.c src/patient.c src/list.c src/advanced.c src/stats.c src/storage.c src/ui.c src/undo.c src/log.c
OBJ = $(SRC:.c=.o)
BIN = urgences

TEST_SRC = tests/test_lists.c src/patient.c src/list.c src/advanced.c src/storage.c src/app.c src/undo.c src/log.c
TEST_OBJ = $(TEST_SRC:.c=.o)
TEST_BIN = tests/test_lists

.PHONY: all run test valgrind clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $(OBJ)

$(TEST_BIN): $(TEST_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $(TEST_OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

tests/%.o: tests/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

run: $(BIN)
	./$(BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

valgrind: $(TEST_BIN)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 ./$(TEST_BIN)

clean:
	rm -f $(OBJ) $(TEST_OBJ) $(BIN) $(TEST_BIN) tests/.roundtrip.csv tests/.corrupt.csv
