# Makefile on Windows - By x7890
BUILD := build
VERSION := 0.1.6

SRCS := $(wildcard *.c)
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))
CFLAGS += -mcpu=cortex-m0 -mthumb -Os
CFLAGS += -fno-delete-null-pointer-checks
CFLAGS += -Wall -Wextra -Wno-unused-function -Wno-array-bounds
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -fno-builtin
# CFLAGS += -save-temps -fverbose-asm
CFLAGS += -flto
CFLAGS += -DVERSION=\"$(VERSION)\"

LDFLAGS += -mcpu=cortex-m0 -mthumb -T linker.ld -nostartfiles
LDFLAGS += -Wl,--gc-sections

target: boot.packed.bin
size:
	arm-none-eabi-nm -S $(BUILD)/boot.elf
clean:
	-rmdir /s /q $(BUILD)

$(BUILD):
	mkdir $(BUILD)
$(BUILD)/%.o: %.c Makefile | $(BUILD)
	arm-none-eabi-gcc -c $< -MMD -MP -o $@ $(CFLAGS)
$(BUILD)/boot.elf: $(OBJS) Makefile linker.ld | $(BUILD)
	arm-none-eabi-gcc $(LDFLAGS) $(OBJS) -o $@
	arm-none-eabi-size $@
boot.raw.bin: $(BUILD)/boot.elf Makefile
	arm-none-eabi-objcopy -O binary $< $@
boot.packed.bin: boot.raw.bin k5utils.psm1
	powershell -ExecutionPolicy Bypass -Command "Import-Module ./k5utils.psm1 -Force; [IO.File]::WriteAllBytes('$@', (Protect-Firmware ([IO.File]::ReadAllBytes('$<')) '$(VERSION)' $$true))"
-include $(wildcard $(BUILD)/*.d)


# 通过串口烧录固件
PORT := COM100
flash: boot.raw.bin
	powershell -ExecutionPolicy Bypass -Command "Import-Module ./k5utils.psm1 -Force; try { $$port = New-Port '$(PORT)'; Send-Version $$port '*OEFW-NONE'; Start-Sleep 1; Write-Flash $$port 0x00000 ([IO.File]::ReadAllBytes('$<')) } finally { $$port.Close() }"
flash_packed: boot.packed.bin
	powershell -ExecutionPolicy Bypass -Command "Import-Module ./k5utils.psm1 -Force; try { $$port = New-Port '$(PORT)'; Send-Version $$port '*OEFW-NONE'; Start-Sleep 1; Write-Flash $$port 0x00000 (Unprotect-Firmware ([IO.File]::ReadAllBytes('$<'))) } finally { $$port.Close() }"
# 通过串口读取前几个信道名，以测试串口是否可用
read_channel:
	powershell -ExecutionPolicy Bypass -Command "Import-Module ./k5utils.psm1 -Force; try { $$port = New-Port '$(PORT)'; [Text.Encoding]::Default.GetString((Read-EEPROM $$port 0x0F50 64)) } finally { $$port.Close() }"

# 拆机后使用OpenOCD烧录固件
flash_openocd: boot.raw.bin
	openocd -f dp32g030.cfg -c "flash_mask 0" -c "flash_file 0 {$<}" -c "shutdown"
flash_official: boot_switch/boot_qs.bin
	openocd -f dp32g030.cfg -c "flash_mask 0" -c "flash_file 0 {$<}" -c "shutdown"
flash_losehu: boot_switch/boot_losehu.bin
	openocd -f dp32g030.cfg -c "flash_mask 0" -c "flash_file 0 {$<}" -c "shutdown"
