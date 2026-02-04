# Toolchain paths
TOOLCHAIN_PATH ?= /home/piotrek/Pulpit/dev/486/asm/clang/i686-elf-gcc/bin
CC := $(TOOLCHAIN_PATH)/i686-elf-gcc
OBJDUMP := $(TOOLCHAIN_PATH)/i686-elf-objdump
OBJCOPY := $(TOOLCHAIN_PATH)/i686-elf-objcopy
LD := $(TOOLCHAIN_PATH)/i686-elf-ld
AS := $(TOOLCHAIN_PATH)/i686-elf-as

# Directories
OBJ_DIR := obj
TMP_DIR := tmp
OUT_DIR := out

BIN_NAME := program

# Compiler and linker flags
CFLAGS := -ffunction-sections -ffreestanding -march=i486 -mtune=i486 -nostdlib -nodefaultlibs -Os -I../../stdlibs/include/ -I../../syslibs/include/
LDFLAGS := -lgcc -Os

# Source files
SOURCES := main.c $(TMP_DIR)/api.c
OBJS := $(addprefix $(OBJ_DIR)/, $(SOURCES:.c=.o))

# Targets
.PHONY: all clean

all: $(OUT_DIR)/$(BIN_NAME).bin

# api.c copy
$(TMP_DIR)/api.c: ../../out/api.c
	@mkdir -p $(TMP_DIR)
	cp $< $(TMP_DIR)/api.c

# Compile C source files into object files
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Link object files into an ELF file
$(TMP_DIR)/$(BIN_NAME).elf: $(OBJS) 
	@mkdir -p $(TMP_DIR)
	$(LD) -T linker.ld -Map=$(TMP_DIR)/output.map -nostdlib $^ -o $@

# Convert ELF file to a raw binary
$(OUT_DIR)/$(BIN_NAME).bin: $(TMP_DIR)/$(BIN_NAME).elf
	@mkdir -p $(OUT_DIR)
	$(OBJCOPY) -O binary $< $@

# Clean build artifacts
clean:
	rm -rf $(OBJ_DIR) $(TMP_DIR) $(OUT_DIR)