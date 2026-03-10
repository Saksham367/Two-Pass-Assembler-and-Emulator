# CS2206 MiniProject - SIMPLEX Architecture
# Author: Saksham Agarwal

# Compiler and Flags
CC = gcc
CFLAGS = -std=c89 -pedantic -W -Wall

# Default target to build both assembler and emulator
all: asm emu

# Rule to build the Assembler
asm: src/asm.c
	$(CC) $(CFLAGS) src/asm.c -o asm

# Rule to build the Emulator
emu: src/emu.c
	$(CC) $(CFLAGS) src/emu.c -o emu

# Rule to clean up compiled binaries and generated test files
clean:
	rm -f asm emu *.o *.lst *.log