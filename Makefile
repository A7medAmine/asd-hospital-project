CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -O2 -D_POSIX_C_SOURCE=200809L
INCLUDES = -Isrc

SRC = src/main.c src/app.c src/patient.c src/list.c src/advanced.c src/stats.c src/storage.c src/ui.c
OBJ = $(SRC:.c=.o)
BIN = urgences

.PHONY: all run clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $(OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

run: $(BIN)
	./$(BIN)

clean:
	rm -f $(OBJ) $(BIN)
