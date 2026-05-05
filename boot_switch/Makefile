# Makefile on Windows - By x7890


SRCS := main.c ../core.c ../lcd.c
CFLAGS += -I..
CFLAGS += -mcpu=cortex-m0 -Os -mthumb
CFLAGS += -Wall -Wextra -Wno-unused-function -Wno-array-bounds
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -fno-builtin

LDFLAGS += -mcpu=cortex-m0 -mthumb -T linker.ld -nostartfiles
LDFLAGS += -Wl,--gc-sections

boot_switch.packed.bin: boot_switch.raw.bin ../k5utils.psm1
	powershell -ExecutionPolicy Bypass -Command "Import-Module ../k5utils.psm1 -Force; [IO.File]::WriteAllBytes('$@', (Protect-Firmware ([IO.File]::ReadAllBytes('$<')) 'NONE' $$true))"
%.raw.bin: %.elf
	arm-none-eabi-objcopy -O binary $< $@
%.elf: $(SRCS) Makefile linker.ld
	arm-none-eabi-gcc $(SRCS) -o $@ $(CFLAGS) $(LDFLAGS)
	arm-none-eabi-size $@
clean:
	-del boot_switch*
