#pragma once
#include "core.h"
// By x7890

// LCD屏幕(SPI0)
#define LCD_W 128
#define LCD_H 8
void LCD_Init(uint8_t contrast);
static inline void LCD_Goto(uint8_t y, uint8_t x) {
    extern void _LCD_Goto(uint32_t yx);
    _LCD_Goto(y | x << 8);
}

// \2xx: 0xx个空格; \00x: 跳转到x行; \t: 反显; \v: 下划线; \f: 清屏并跳转到左上角
void putch(uint8_t ch);
void puthex(uint8_t dec);
void puts(const char *str);

static inline char dec2hex(uint8_t dec) {
    return dec <= 9 ? dec + '0' : dec - 10 + 'A';
}
