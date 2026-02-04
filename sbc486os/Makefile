TOOLCHAIN_PATH ?= /opt/i686-elf-gcc/bin
CC := $(TOOLCHAIN_PATH)/i686-elf-gcc
OBJDUMP := $(TOOLCHAIN_PATH)/i686-elf-objdump
OBJCOPY := $(TOOLCHAIN_PATH)/i686-elf-objcopy
LD := $(TOOLCHAIN_PATH)/i686-elf-ld
AS := $(TOOLCHAIN_PATH)/i686-elf-as
NASM := nasm

OBJ_DIR := obj
TMP_DIR := tmp
OUT_DIR := out

PYTHON3_BIN := python3
GEN_JUMPTABLE := calls/generate_jumptable.py

CFLAGS := -ffreestanding -march=i486 -mtune=i486 -nostdlib -nodefaultlibs -Os -I./stdlibs/include/ -I./syslibs/include/
LDFLAGS := -lgcc -Os 

SOURCES := main.c \
	stdlibs/src/ctype.c stdlibs/src/math.c stdlibs/src/stdlib.c stdlibs/src/string.c stdlibs/src/printf.c \
	syslibs/src/m68681_uart.c syslibs/src/counter_nmi.c syslibs/src/i8255.c syslibs/src/ide.c syslibs/src/fat16.c \
	syslibs/src/tvga.c

OBJS := $(addprefix $(OBJ_DIR)/, $(SOURCES:.c=.o))

PROGRAMS_DIR := programs
PROGRAMS_OUT_DIR := $(OUT_DIR)/programs

.PHONY: all clean programs

all: $(OUT_DIR)/api.c $(OUT_DIR)/rom.bin programs

rom: $(OUT_DIR)/rom.bin

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TMP_DIR)/kernel.elf: $(OBJS)
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -Wl,-Tlinker.ld,--whole-archive,-Map=$(TMP_DIR)/output.map $^ -Wl,--no-whole-archive $(LDFLAGS) -o $(TMP_DIR)/kernel.elf

# sections of C code for assembly code
$(TMP_DIR)/sections.inc: $(TMP_DIR)/kernel.elf
	@mkdir -p $(TMP_DIR)

	@DATA_LOAD=$$($(OBJDUMP) -t $(TMP_DIR)/kernel.elf | grep ' data_load' | awk '{print $$1}'); \
	DATA_START=$$($(OBJDUMP) -t $(TMP_DIR)/kernel.elf | grep ' data_start' | awk '{print $$1}'); \
	DATA_END=$$($(OBJDUMP) -t $(TMP_DIR)/kernel.elf | grep ' data_end' | awk '{print $$1}'); \
	BSS_START=$$($(OBJDUMP) -t $(TMP_DIR)/kernel.elf | grep ' bss_start' | awk '{print $$1}'); \
	BSS_END=$$($(OBJDUMP) -t $(TMP_DIR)/kernel.elf | grep ' bss_end' | awk '{print $$1}'); \
	ENTRY_POINT=$$($(OBJDUMP) -t $(TMP_DIR)/kernel.elf | grep ' main' | grep '.text' | awk '{print $$1}'); \
	\
	echo "%define data_load 0x$${DATA_LOAD}" > $(TMP_DIR)/sections.inc; \
	echo "%define data_start 0x$${DATA_START}" >> $(TMP_DIR)/sections.inc; \
	echo "%define data_end 0x$${DATA_END}" >> $(TMP_DIR)/sections.inc; \
	echo "%define bss_start 0x$${BSS_START}" >> $(TMP_DIR)/sections.inc; \
	echo "%define bss_end 0x$${BSS_END}" >> $(TMP_DIR)/sections.inc; \
	echo "%define kernel_entry 0x$${ENTRY_POINT}" >> $(TMP_DIR)/sections.inc;

$(TMP_DIR)/boot.bin: asm/boot.asm $(TMP_DIR)/sections.inc
	@mkdir -p $(TMP_DIR)
	$(NASM) -f bin asm/boot.asm -o $(TMP_DIR)/boot.bin -i asm/ -i tmp/

$(TMP_DIR)/kernel.bin: $(TMP_DIR)/kernel.elf
	@mkdir -p $(TMP_DIR)
	$(OBJCOPY) -O binary $(TMP_DIR)/kernel.elf $(TMP_DIR)/kernel.bin

# jumptable: API for programs
$(TMP_DIR)/jumptable.bin: $(TMP_DIR)/kernel.elf
	@mkdir -p $(OUT_DIR)
	@nm $(TMP_DIR)/kernel.elf | grep ' T ' > $(TMP_DIR)/symbols.txt


$(OUT_DIR)/api.c: $(TMP_DIR)/jumptable.bin
# offset 0x1F800 is equal to 0x000FF800 in address space
# relative jumps used, when changing base addr, check calls/jumptable.ld
	$(PYTHON3_BIN) $(GEN_JUMPTABLE) $(TMP_DIR)/symbols.txt $(TMP_DIR)/jumptable.s $(OUT_DIR)/api.c 0x000FF800 
	@echo
	$(AS) -o $(TMP_DIR)/rom_jumptable.o $(TMP_DIR)/jumptable.s -march=i486
	$(LD) -T calls/jumptable.ld -o $(TMP_DIR)/jumptable.bin $(TMP_DIR)/rom_jumptable.o

	@echo "API implementation created: $(OUT_DIR)/api.c"


$(OUT_DIR)/rom.bin: $(TMP_DIR)/boot.bin $(TMP_DIR)/kernel.bin $(TMP_DIR)/jumptable.bin
	@mkdir -p $(OUT_DIR)
	@echo
# create empty 128 KB ROM
	dd if=/dev/zero of=$(OUT_DIR)/rom.bin bs=128k count=1 conv=notrunc
# copy boot.bin to ROM
	dd if=$(TMP_DIR)/boot.bin of=$(OUT_DIR)/rom.bin conv=notrunc
# copy C kernel to ROM 
# beginning of C 512*2 = 1024 = 0x400, see linker.ld
	dd if=$(TMP_DIR)/kernel.bin of=$(OUT_DIR)/rom.bin bs=512 seek=2 conv=notrunc 
# copy jumptable to 0x1F800 (0x1F800 = 129024 / 64 = 8064)
	dd if=$(TMP_DIR)/jumptable.bin of=$(OUT_DIR)/rom.bin bs=16 seek=8064 conv=notrunc 

# add JMP E000:0000 at the end of ROM (unused as created by nasm at this moment)
#	/usr/bin/printf '\xEA\x00\x00\x00\xE0' | dd of=$(OUT_DIR)/rom.bin bs=1 seek=$$((128*1024 - 16)) conv=notrunc

	@echo
	@echo "ROM image created: $(OUT_DIR)/rom.bin"

# display % of C code binary usage in allocated rom space
#
# boot_size must be set to beginning of C code. table
# Reserved is space reserved for init vector and jump. FF800-FFFFF: 0x800 / 2048 bytes
	@BOOT_SIZE=400 \
	RESERVED=2048 \
	KERNEL_SIZE=$$(stat -c '%s' $(TMP_DIR)/kernel.bin); \
	MAX_SIZE=131072; \
	AVAILABLE_C_SPACE=$$(( $$MAX_SIZE - $$BOOT_SIZE - $$RESERVED)); \
	 if [ $$AVAILABLE_C_SPACE -gt 0 ]; then \
        PCT=$$(awk 'BEGIN { printf "%.1f", (100.0 * '$$KERNEL_SIZE') / '$$AVAILABLE_C_SPACE' }'); \
    else \
        PCT=0; \
    fi; \
    echo "C code uses $$PCT% of allocated space in ROM"
	@echo


# Target to build all programs
programs: $(OUT_DIR)/api.c
	@mkdir -p $(PROGRAMS_OUT_DIR)
	@for dir in $(PROGRAMS_DIR)/*; do \
		if [ -d $$dir ]; then \
			echo "Building program in $$dir..."; \
			$(MAKE) -C $$dir; \
			cp $$dir/out/*.bin $(PROGRAMS_OUT_DIR)/; \
		fi \
	done
	@echo
	@echo "All programs built and copied to $(PROGRAMS_OUT_DIR)"


clean:
	rm -rf $(OBJ_DIR) $(TMP_DIR) $(OUT_DIR)
	@for dir in $(PROGRAMS_DIR)/*; do \
		if [ -d $$dir ]; then \
			$(MAKE) -C $$dir clean; \
		fi \
	done
