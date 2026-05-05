#pragma once
#include "registers.h"
// By x7890

typedef struct {
    uint16_t _tick;
    uint16_t _uart_buf;
    uint16_t _delay;
    uint16_t _KeyScan;
    uint16_t _IIC_Op;
    uint16_t _EEPROM_Op;
    uint16_t _UART_Pull;
    uint16_t _UART_Reply;
    uint16_t _LCD_Goto;
    uint16_t _putch;
    uint16_t _puts;
} API_List_TypeDef;
#define SRAM_OFFSET 0x20000000U
extern API_List_TypeDef *apis;


// GPIO: GPIO, PIN
#define KEY_ROW1     0,  3 // ROW1, INPUT, SIDE1
#define KEY_ROW2     0,  4 // ROW2, INPUT, SIDE2
#define KEY_ROW3     0,  5 // ROW3, INPUT
#define KEY_ROW4     0,  6 // ROW4, INPUT
#define VBAT_ADC     0,  9 // INPUT, ADC-CH4
#define IIC_SCL      0, 10 // COL1, OUTPUT
#define IIC_SDA      0, 11 // COL2, OUTPUT/INPUT
#define VOICE_D0     0, 12 // COL3, OUTPUT
#define VOICE_D1     0, 13 // COL4, OUTPUT
#define LED_CHARGE   0, 14 // INPUT?
#define BACK_LIGHT   1,  6 // OUTPUT?
#define LCD_A0       1,  9 // OUTPUT, 0-CMD, 1-DAT
#define BK1080_PWR   1, 15 // OUTPUT, 0-开启, 1-关闭
#define BK4819_SCN   2,  0 // OUTPUT
#define BK4819_SCK   2,  1 // OUTPUT
#define BK4819_SDA   2,  2 // OUTPUT/INPUT
#define LED_FLASH    2,  3 // OUTPUT
#define LN4898_SD    2,  4 // OUTPUT, 0-静音, 1-开启
#define KEY_PTT      2,  5 // INPUT
static inline void pinMode(uint8_t port, uint8_t pin, uint8_t isOut) { (isOut) ? (GPIO[port].DIR |= (1U << pin)) : (GPIO[port].DIR &= ~(1U << pin)); }
static inline void pinModeToggle(uint8_t port, uint8_t pin) { GPIO[port].DIR ^= (1U << pin); }
static inline uint8_t digitalRead(uint8_t port, uint8_t pin) { return !!(GPIO[port].DATA & (1U << pin)); }
static inline void digitalToggle(uint8_t port, uint8_t pin) { GPIO[port].DATA ^= (1U << pin); }
// static inline void digitalWrite(uint8_t port, uint8_t pin, uint8_t val) { (val) ? (GPIO[port].DATA |= (1U << pin)) : (GPIO[port].DATA &= ~(1U << pin)); }
static inline void digitalWrite(uint8_t port, uint8_t pin, uint8_t val) { 
    if (!!val) {
        asm("svc %0"::"I"((pin << 3) | (port << 1) | 1):"r0");
    } else {
        asm("svc %0"::"I"((pin << 3) | (port << 1) | 0):"r0");
    }
}

static inline void Backlight_SetBrightness(uint16_t brightness) { PWM_PLUS0->CH_COMP[0] = brightness; }
static inline void Backlight_Enable(void) { PWM_PLUS0->GEN = (1U << 24) | (1U << 16); } // CH0_OE, CH0_OUTINV
static inline void Backlight_Disable(void) { PWM_PLUS0->GEN = 0; }
static inline void Backlight_Toggle(void) { PWM_PLUS0->GEN ^= (1U << 24) | (1U << 16); }

static inline void Speaker_Enable(void) { digitalWrite(LN4898_SD, 1); }
static inline void Speaker_Disable(void) { digitalWrite(LN4898_SD, 0); }
static inline void Speaker_Toggle(void) { digitalToggle(LN4898_SD); }

// 扫描并获取按键，需要持续扫描直到按键抬起
enum {
    VK_NONE = 32,
    VK_M = 15, VK_UP = 14, VK_DN = 13, VK_EXIT = 12,
    VK_1 = 1, VK_2 = 2, VK_3 = 3, VK_STAR = 10,
    VK_4 = 4, VK_5 = 5, VK_6 = 6, VK_0 = 0,
    VK_7 = 7, VK_8 = 8, VK_9 = 9, VK_F = 11,
    VK_SIDE1 = 16, VK_SIDE2 = 17, VK_PTT = 18,
};
static inline uint32_t KeyScan(void) { return ((uint32_t (*)(void))(uint32_t)(apis->_KeyScan))(); }


// Time
#define FOSC 48000000UL
#define tick (*(volatile uint32_t*)(apis->_tick|SRAM_OFFSET))
#define EVERY_MS(ms, ...) do { static uint32_t last_tick = 1U << 16; if ((uint32_t)(tick - last_tick) >= (ms)) { __VA_ARGS__; last_tick = tick; } } while(0) // 每隔多少ms执行指定语句块，需在main()的主循环中定期调用
static inline void delay(uint32_t ms) { ((void (*)(uint32_t ms))(uint32_t)(apis->_delay))(ms); }
static inline void IWDT_Stop(void) { IWDT->CTRL = 0; }
static inline void IWDT_Feed(void) { IWDT->FEED = 0x55; }
static inline void IWDT_Start(uint16_t ms) {
    IWDT->LOAD = FOSC / (4096 / 4) * ms / 4 / 1000;
    IWDT->CTRL = (1U << 1) | (1U << 0);
}

// UART
#define rx_buf (*(uint8_t**)(apis->_uart_buf|SRAM_OFFSET))
#define tx_buf (rx_buf+300)
#define rx_buf_u16 ((uint16_t*)rx_buf)
#define tx_buf_u16 ((uint16_t*)tx_buf)
#define rx_content (void*)(rx_buf+8)
#define tx_content (void*)(tx_buf+8)
static inline int UART_Pull(void) { return ((int (*)(void))(uint32_t)(apis->_UART_Pull))(); } // 查询并解码数据, 放到tx_buf中, 返回值: 0, 无数据; >0, 有标准格式数据, 返回命令号; -1, CRC错误; -2, 有其他数据
static inline void UART_Reply(uint16_t cmd, uint16_t len) { ((void (*)(uint16_t cmd, uint16_t len))(uint32_t)(apis->_UART_Reply))(cmd, len); } // 将rx_content中长度为len的数据封装加密格式并发送

// IIC
static inline uint32_t I2C_Write(uint32_t wr_data) { return ((uint32_t (*)(uint32_t wr_data, uint8_t op))(uint32_t)(apis->_IIC_Op))(wr_data, 0); }
static inline uint32_t I2C_Read(uint8_t ack) { return ((uint32_t (*)(uint32_t wr_data, uint8_t op))(uint32_t)(apis->_IIC_Op))(ack, 1); }
static inline void I2C_Start(void) { ((uint32_t (*)(uint32_t wr_data, uint8_t op))(uint32_t)(apis->_IIC_Op))(0, 2); }
static inline void I2C_Stop(void) { ((uint32_t (*)(uint32_t wr_data, uint8_t op))(uint32_t)(apis->_IIC_Op))(0, 3); }
static inline void EEPROM_Read(uint32_t addr, void *buf, uint32_t total) { ((void (*)(uint32_t addr, uint8_t *buf, uint32_t total, uint8_t isWrite))(uint32_t)(apis->_EEPROM_Op))(addr, (uint8_t *)buf, total, 0); }
static inline void EEPROM_Write(uint32_t addr, const void *buf, uint32_t total) { ((void (*)(uint32_t addr, uint8_t *buf, uint32_t total, uint8_t isWrite))(uint32_t)(apis->_EEPROM_Op))(addr, (uint8_t *)buf, total, 1); }

// LCD
static inline void putch(char ch) { ((void (*)(int ch))(uint32_t)(apis->_putch))(ch); } // \2xx: 0xx个空格; \00x: 跳转到x行; \t: 反显; \v: 下划线; \f: 清屏
static inline void LCD_Goto(uint8_t y, uint8_t x) { ((void (*)(uint32_t yx))(uint32_t)(apis->_LCD_Goto))(y | x << 8); }
static inline char dec2hex(uint8_t dec) { return dec <= 9 ? dec + '0' : dec - 10 + 'A'; }
static inline void puts(const char *str) { ((void (*)(const char *str))(uint32_t)(apis->_puts))(str); }
static void LCD_Send(uint8_t data) { SPI0->WDR = data; }
static void LCD_WaitSendDone(void) { while (!(SPI0->FIFOST & (1U << 3))); delay(1); }
static void LCD_WaitCanSend(void) { while (!!(SPI0->FIFOST & (1U << 4))); }
static inline void LCD_Cmd(void) { digitalWrite(LCD_A0, 0); }
static inline void LCD_Dat(void) { digitalWrite(LCD_A0, 1); }
static inline void LCD_SetContrast(uint8_t contrast) { LCD_Cmd(), LCD_Send(0b10000001), LCD_Send(contrast), LCD_Dat(); }
