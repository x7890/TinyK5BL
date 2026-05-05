#include "core.h"
#include "lcd.h"
// By x7890

__attribute__((section(".version"), used))
static const char version[4*7] = "\r\nBoot switcher By x7890\r\n";

// Original qs, losehu binaries from https://github.com/losehu/uv-k5-bootloader-custom
__attribute__((aligned(4))) extern const uint8_t boot_qs[4096];
__attribute__((aligned(4))) extern const uint8_t boot_losehu[4096];
asm(
    ".align 4\n"
    "boot_qs:\n"
    ".incbin \"boot_qs.bin\"\n"
    ".space 4096 - (. - boot_qs), 0x00\n"
);
asm(
    ".align 4\n"
    "boot_losehu:\n"
    ".incbin \"boot_losehu.bin\"\n"
    ".space 4096 - (. - boot_losehu), 0x00\n"
);


void flash(uint32_t dst, uint32_t src) {
    LCD_Goto(2, 0); puts("Flashing ");
    for (uint32_t i = 0; i < 1024*4/256; i++) {
        uint8_t buf[256] __attribute__((aligned(4)));
        FLASH_Read(src+256*i, buf, 256);
        FLASH_Write(dst+256*i, buf);
        putch('*');
    }
    LCD_Goto(3, 0); puts("    Done!                ");
    for (;;) {
        delay(500);
        digitalToggle(LED_FLASH);
    }
}

int main(void) {
    System_Init();
    Backlight_Disable();
    delay(150); // 等待串口模块上电(如有外接)，防止误认为PTT按键按下
    LCD_Init(40);
    Backlight_SetBrightness(50);
    Backlight_Enable();

    puts("\vBootloader switch - x7890\v");
    
    uint8_t mask = FLASH_GetMask_KB();
    GPIOA->DATA |= 0b1111U << 10;
    delay(10);
    if (mask) {
        // User mode
        LCD_Goto(2, 0); puts("SIDE1: Quansheng Official");
        LCD_Goto(3, 0); puts("SIDE2: Losehu Bootloader ");
        LCD_Goto(5, 0); puts("  Please note that Losehu");
        LCD_Goto(6, 0); puts("Bootloader requires extra");
        LCD_Goto(7, 0); puts("EEPROM data to work.     ");
        for (;;) {
            // 亮灯后，按PTT开始烧录BootLoader
            if (!digitalRead(KEY_ROW1)) flash(0x0F000, (uint32_t)&boot_qs);
            if (!digitalRead(KEY_ROW2)) flash(0x0F000, (uint32_t)&boot_losehu);
        }
    } else {
        // BootLoader mode
        LCD_Goto(2, 0); puts("Flash this bin as an App,");
        LCD_Goto(3, 0); puts("not as a Bootloader.     ");
        for (;;) {
            delay(500);
            Backlight_Toggle();
        }
    }
    for (;;) ;
}
