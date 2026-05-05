#pragma once
#include "registers.h"
// By x7890

void memcpy(void *dst, const volatile void *src, uint32_t len);
void memset(void *dst, uint8_t val, uint32_t len);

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
// 需要提前将PORTCON->IE对应位也设置为1
static inline void pinMode(uint8_t port, uint8_t pin, uint8_t isOut) {
    if (isOut) {
        GPIO[port].DIR |= (1U << pin);
    } else {
        GPIO[port].DIR &= ~(1U << pin);
    }
}
static inline uint8_t digitalRead(uint8_t port, uint8_t pin) {
    return !!(GPIO[port].DATA & (1U << pin));
}
static inline void digitalToggle(uint8_t port, uint8_t pin) {
    GPIO[port].DATA ^= (1U << pin);
}
static inline void digitalWrite(uint8_t port, uint8_t pin, uint8_t val) { 
    if (!!(val)) {
        asm("svc %0"::"I"((pin << 3) | (port << 1) | 1):"r0");
    } else {
        asm("svc %0"::"I"((pin << 3) | (port << 1) | 0):"r0");
    }
}

// System
#define FOSC     48000000UL
#define PWMP0_FREQ   5000U // PWM频率
#define PWMP0_PERIOD 1000U // PWM计数上限
#define TICK_FREQ    1000U // SysTick频率
void System_Init(void);
void delay(uint32_t ms);
void delay_us(uint32_t us);
extern volatile uint32_t tick; // SysTick中断计数
#define EVERY_MS(ms, ...) do { \
    static uint32_t last_tick = 1U << 16; \
    if ((uint32_t)(tick - last_tick) >= (ms)) { \
        __VA_ARGS__; last_tick = tick; \
    } } while(0)
// Backlight
static inline void Backlight_SetBrightness(uint16_t brightness) {
    PWM_PLUS0->CH_COMP[0] = brightness;
}
static inline void Backlight_Enable(void) {
    PWM_PLUS0->GEN = (1U << 24) | (1U << 16); // CH0_OE, CH0_OUTINV
}
static inline void Backlight_Disable(void) {
    PWM_PLUS0->GEN = 0;
}
static inline void Backlight_Toggle(void) {
    PWM_PLUS0->GEN ^= (1U << 24) | (1U << 16);
}
// IWDT
static inline void IWDT_Feed(uint16_t ms) {
    IWDT->LOAD = FOSC / (4096 / 4) * ms / 4 / 1000;
}
static inline void IWDT_Start(void) {
    IWDT->CTRL = (0U << 1) | (1U << 0);
}
static inline void IWDT_Stop(void) {
    IWDT->CTRL = 0;
}

// FLASH
static inline uint8_t FLASH_GetMask_KB(void) {
    return (FLASH->MASK & 0x03) * 2; // 0, 2, 4, 8 KB
}
__attribute__((section(".data"), noinline, aligned(4))) void FLASH_Reboot(uint8_t toBootLoader);
__attribute__((section(".data"), noinline, aligned(4))) void FLASH_Write(uint32_t addr, const void *src); // fixed len = 256
static inline void FLASH_Read(uint32_t addr, void *dest, uint32_t len) { memcpy(dest, (volatile void*)addr, len); }

// GPIO
enum {
    VK_NONE = 32,
    VK_M = 15, VK_UP = 14, VK_DN = 13, VK_EXIT = 12,
    VK_1 = 1, VK_2 = 2, VK_3 = 3, VK_STAR = 10,
    VK_4 = 4, VK_5 = 5, VK_6 = 6, VK_0 = 0,
    VK_7 = 7, VK_8 = 8, VK_9 = 9, VK_F = 11,
    VK_SIDE1 = 16, VK_SIDE2 = 17, VK_PTT = 18,
};
uint32_t KeyScan(void);

// IIC
static inline uint32_t IIC_Write(uint32_t wr_data) {
    extern uint32_t _IIC_Op(uint32_t wr_data, uint8_t op);
    return _IIC_Op(wr_data, 0);
}
static inline uint32_t IIC_Read(uint8_t ack) {
    extern uint32_t _IIC_Op(uint32_t wr_data, uint8_t op);
    return _IIC_Op(ack, 1);
}
static inline void IIC_Start(void) {
    extern uint32_t _IIC_Op(uint32_t wr_data, uint8_t op);
    _IIC_Op(0, 2);
}
static inline void IIC_Stop(void) {
    extern uint32_t _IIC_Op(uint32_t wr_data, uint8_t op);
    _IIC_Op(0, 3);
}
// EEPROM
static inline void EEPROM_Read(uint32_t addr, void *buf, uint32_t total) {
    void _EEPROM_Op(uint32_t addr, uint8_t *buf, uint32_t total, uint8_t isWrite);
    _EEPROM_Op(addr, (uint8_t *)buf, total, 0);
}
static inline void EEPROM_Write(uint32_t addr, const void *buf, uint32_t total) {
    void _EEPROM_Op(uint32_t addr, uint8_t *buf, uint32_t total, uint8_t isWrite);
    _EEPROM_Op(addr, (uint8_t *)buf, total, 1);
}
