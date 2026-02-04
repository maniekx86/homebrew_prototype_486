#!/bin/bash
set -eux

ROM_SIZE=$((128*1024))
C_ENTRY_ROM=0xE0100

# Assemble boot code
nasm -f bin crt0.asm -o crt0.bin

nasm -f elf32 startjmp.asm -o startjmp.o

# Build C code
i686-linux-gnu-gcc -m32 -march=i486 -ffreestanding -nostdlib -fno-builtin -O0 -c main.c -o main.o

# Link C code for fixed ROM address (0xE0100)
i686-linux-gnu-ld -T link.ld -o main.elf main.o startjmp.o
i686-linux-gnu-objcopy -O binary main.elf main.bin

# Merge: Place crt0.bin at 0xE0000, main.bin at 0xE0100
dd if=crt0.bin of=rom.bin bs=1 conv=notrunc
dd if=main.bin of=rom.bin bs=1 seek=$((0x0100)) conv=notrunc

# Pad/truncate to 128KB
truncate -s $ROM_SIZE rom.bin

echo "ROM ready: rom.bin ($ROM_SIZE bytes)"