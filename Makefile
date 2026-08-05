# Makefile for the Dot Product kernel benchmark (C + x86-64 ASM)
#
# Targets:
#   make release   -> optimized build (release/dotproduct)
#   make debug     -> unoptimized, debug-symbol build (debug/dotproduct)
#   make clean

CC      = gcc
ASM     = nasm
ASMFLAGS = -f elf64

RELEASE_DIR = build_release
DEBUG_DIR   = build_debug

.PHONY: all release debug clean

all: release debug

release: $(RELEASE_DIR)/dotproduct

debug: $(DEBUG_DIR)/dotproduct

$(RELEASE_DIR)/dotproduct: main.c kernel_asm.asm | $(RELEASE_DIR)
	$(ASM) $(ASMFLAGS) kernel_asm.asm -o $(RELEASE_DIR)/kernel_asm.o
	$(CC) -O2 -o $@ main.c $(RELEASE_DIR)/kernel_asm.o -lm

$(DEBUG_DIR)/dotproduct: main.c kernel_asm.asm | $(DEBUG_DIR)
	$(ASM) $(ASMFLAGS) -g -F dwarf kernel_asm.asm -o $(DEBUG_DIR)/kernel_asm.o
	$(CC) -O0 -g -o $@ main.c $(DEBUG_DIR)/kernel_asm.o -lm

$(RELEASE_DIR):
	mkdir -p $(RELEASE_DIR)

$(DEBUG_DIR):
	mkdir -p $(DEBUG_DIR)

clean:
	rm -rf $(RELEASE_DIR) $(DEBUG_DIR)
