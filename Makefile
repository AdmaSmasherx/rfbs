CROSS ?= riscv64-unknown-elf-
CC := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
ARCH := -march=rv32im_zicsr -mabi=ilp32
CFLAGS := $(ARCH) -Os -g -ffile-prefix-map=$(CURDIR)=. -std=c11 -ffreestanding -fno-common -fno-builtin -fno-pic -fno-pie -msmall-data-limit=0 -ffunction-sections -fdata-sections -Wall -Wextra -Werror -Icommon -Ivendor
LDFLAGS := -nostdlib -nostartfiles -Wl,--gc-sections,--build-id=none -Tcommon/flash.ld
COMMON := common/start.S common/board.c
DEPEND := common/board.h common/flash.ld vendor/K1921VG015.h
NAMES := lab2 lab3_preview lab3_display lab5 lab6 lab7
.PHONY: all clean vectors
all: $(NAMES:%=firmware/%.elf) $(NAMES:%=firmware/%.bin)

$(NAMES:%=firmware/%.elf): | firmware

firmware:
	mkdir firmware

firmware/lab2.elf: lab2/main.c $(COMMON) $(DEPEND)
	$(CC) $(CFLAGS) $(LDFLAGS) $(COMMON) $< -o $@

firmware/lab3_preview.elf: lab3/main.c lab3/frames.h $(COMMON) $(DEPEND)
	$(CC) $(CFLAGS) $(LDFLAGS) -DPREVIEW $(COMMON) $< -o $@

firmware/lab3_display.elf: lab3/main.c lab3/frames.h $(COMMON) $(DEPEND)
	$(CC) $(CFLAGS) $(LDFLAGS) $(COMMON) $< -o $@

SENSOR := common/console.c common/measure.c common/range.c
LIBS := -Wl,--start-group -lc -lgcc -lnosys -Wl,--end-group
firmware/lab5.elf: lab5/i2c_no_irq.c $(SENSOR) common/range.h $(COMMON) $(DEPEND)
	$(CC) $(CFLAGS) $(LDFLAGS) $(COMMON) $(SENSOR) $< $(LIBS) -o $@

firmware/lab6.elf: lab6/main.c lab6/spi.c lab6/spi.h $(SENSOR) common/range.h $(COMMON) $(DEPEND)
	$(CC) $(CFLAGS) $(LDFLAGS) $(COMMON) $(SENSOR) $< lab6/spi.c $(LIBS) -o $@

firmware/lab7.elf: lab7/main.c $(COMMON) $(DEPEND)
	$(CC) $(CFLAGS) $(LDFLAGS) $(COMMON) $< -o $@

firmware/%.bin: firmware/%.elf
	$(OBJCOPY) -O binary $< $@

vectors:
	python lab3/generate.py
clean:
	$(RM) $(NAMES:%=firmware/%.elf) $(NAMES:%=firmware/%.bin)
