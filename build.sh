#!/usr/bin/env bash
# build.sh – alternative build script for Blackjack
# Compiles each source file to an object file, then links the binary.

CC="gcc"
CFLAGS="-Wall -Wextra -Wpedantic -std=c11 -g"
TARGET="blackjack"
SRCS="main.c deck.c hand.c player.c game.c ui.c"

echo "=== Building Blackjack ==="

# Compile each source to an object file
for src in $SRCS; do
    obj="${src%.c}.o"
    echo "  Compiling $src -> $obj"
    $CC $CFLAGS -c "$src" -o "$obj"
    if [ $? -ne 0 ]; then
        echo "ERROR: failed to compile $src"
        exit 1
    fi
done

# Link all object files into the final binary
OBJS="${SRCS//.c/.o}"
echo "  Linking -> $TARGET"
$CC $CFLAGS -o "$TARGET" $OBJS
if [ $? -ne 0 ]; then
    echo "ERROR: linking failed"
    exit 1
fi

echo "=== Build complete: ./$TARGET ==="
