# Makefile on Windows - By x7890
CFLAGS += -mcpu=cortex-m0 -mthumb -Os
CFLAGS += -fno-delete-null-pointer-checks
CFLAGS += -Wall -Wextra -Wno-unused-function
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -fno-builtin
CFLAGS += -fverbose-asm
# CFLAGS += -flto

LDFLAGS += -mcpu=cortex-m0 -mthumb -T linker.ld -nostartfiles
LDFLAGS += -Wl,--gc-sections

COMMON := $(wildcard *.h)
COMMON += bk4819.s

all: app_blink.bin app_fm.bin app_scan.bin

clean:
	-del *.elf *.bin *.s

%.bin: %.elf
	arm-none-eabi-size $<
	arm-none-eabi-objcopy -O binary $< $@
%.elf: %.s $(COMMON) Makefile linker.ld
	arm-none-eabi-gcc $(filter %.s,$^) -o $@ $(LDFLAGS)
%.s: %.c Makefile
	arm-none-eabi-gcc -S $< -o $@ $(CFLAGS)
