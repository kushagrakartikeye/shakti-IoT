# File: firmware/weatherstation/Makefile
# Integrate/place this application in the Shakti SDK tree as required by the
# SDK revision. The project notes use:
#   make software PROGRAM=weatherstation TARGET=artix7_100t

PROGRAM ?= weatherstation
TARGET  ?= artix7_100t

SHAKTI_SDK_DIR ?= ../../../..
SRC_DIR         = .
OUT_DIR         = $(SRC_DIR)/output

INCLUDES += -I$(SHAKTI_SDK_DIR)/bsp/include \
            -I$(SHAKTI_SDK_DIR)/bsp/drivers/i2c \
            -I$(SHAKTI_SDK_DIR)/bsp/drivers/uart \
            -I$(SHAKTI_SDK_DIR)/bsp/drivers/pinmux \
            -I$(SHAKTI_SDK_DIR)/bsp/libs/include \
            -I$(SRC_DIR)

CROSS_COMPILE ?= riscv32-unknown-elf-
CC             = $(CROSS_COMPILE)gcc
OBJCOPY        = $(CROSS_COMPILE)objcopy
SIZE           = $(CROSS_COMPILE)size

CFLAGS  += -march=rv32imac -mabi=ilp32 -O2 -Wall -Wextra -ffunction-sections -fdata-sections $(INCLUDES)
LDFLAGS += -Wl,--gc-sections

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OUT_DIR)/%.o, $(SRCS))
ELF  = $(OUT_DIR)/$(PROGRAM).elf
SHK  = $(OUT_DIR)/$(PROGRAM).shakti

.PHONY: all clean dirs size

all: dirs $(SHK) size

dirs:
	@mkdir -p $(OUT_DIR)

$(OUT_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(SHK): $(ELF)
	$(OBJCOPY) -O binary $< $(OUT_DIR)/$(PROGRAM).bin
	cp $< $@

size: $(ELF)
	$(SIZE) $(ELF)

clean:
	rm -rf $(OUT_DIR)
