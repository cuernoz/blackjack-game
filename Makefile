# Makefile for Blackjack
# Builds object files for each source module, then links the final binary.

CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -std=c11 -g
TARGET  = blackjack

# Source and object files
SRCS    = main.c deck.c hand.c player.c game.c ui.c
OBJS    = $(SRCS:.c=.o)

# ── Default target ───────────────────────────────────────────────────────────
all: $(TARGET)

# ── Link ─────────────────────────────────────────────────────────────────────
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Build complete: ./$(TARGET)"

# ── Compile each source to an object file ────────────────────────────────────
%.o: %.c blackjack.h
	$(CC) $(CFLAGS) -c -o $@ $<

# ── Phony targets ─────────────────────────────────────────────────────────────
.PHONY: all clean run

clean:
	rm -f $(OBJS) $(TARGET)
	@echo "Cleaned."

run: $(TARGET)
	./$(TARGET)
