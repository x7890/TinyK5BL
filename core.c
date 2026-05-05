#include "core.h"
// By x7890

void memcpy(void *dst, const volatile void *src, uint32_t len) {
    uint8_t *dst_ = dst, *dst_end = dst + len;
    const volatile uint8_t *src_ = src;
    while (dst_ != dst_end) *dst_++ = *src_++;
}
void memset(void *dst, uint8_t val, uint32_t len) {
    uint8_t *dst_ = dst, *dst_end = dst + len;
    while (dst_ != dst_end) *dst_++ = val;
}

volatile uint32_t tick;
void Default_Handler(void) { 
    
}
void SysTick_Handler(void) {
    ++tick;
}

__attribute__((section(".data"), noinline, aligned(4))) static void FLASH_Init(void);
void System_Init(void) {
    // SRAM初始化
    extern uint8_t _sidata, _sdata, _edata;
    extern uint8_t _sbss, _ebss;
    // for (uint8_t *src = &_sidata, *dst = &_sdata; dst != &_edata; )
    //     *dst++ = *src++;
    // for (uint8_t *dst = &_sbss; dst != &_ebss; )
    //     *dst++ = 0;
    memcpy(&_sdata, &_sidata, &_edata-&_sdata);
    memset(&_sbss, 0, &_ebss-&_sbss);

    // 系统时钟
    // SYSCON->CLK_SEL = 0b001 << 4; // RCLF
    SYSCON->CLK_SEL = 0; // RCHF, 默认
    PMU->SRC_CFG = 0x1; // RCHF从默认24MHz切换到48MHz
    SYSCON->DEV_CLK_GATE = // P83 时钟使能
        (0U << 28) | (1U << 27) | // AES, CRC
        (1U << 25) | // ADC
        (0U << 24) | (1U << 23) | // WWDT, IWDT
        (1U << 22) | // RTC
        (0U << 21) | (1U << 20) | // PWM_PLUS 1, 0
        (0U << 18) | (0U << 17) | // PWM_BASE 1, 0
        (0U << 16) | (0U << 15) | // TIMER_PLUS 1, 0
        (0U << 14) | (0U << 13) | (0U << 12) | // TIMER_BASE 2, 1, 0
        (0U << 11) | (1U << 10) | // SPI 1, 0
        (0U <<  8) | (1U <<  7) | (0U << 6) | // UART 2, 1, 0
        (0U <<  5) | (0U <<  4) | // IIC 1, 0
        (1U <<  2) | (1U <<  1) | (1U << 0); // GPIO C, B, A
        
    // GPIO
    PORTCON->SEL[0] = 0x10000000U; // A7~A0: A7-TX1
    PORTCON->SEL[1] = 0x05000051U; // A15~A8: A15-AIN14 A9-AIN4 A8-RX1
    PORTCON->SEL[2] = 0x11000000U; // B7~B0: B7-SSN0 B6-PWMP0-CH0
    PORTCON->SEL[3] = 0x01001101U; // B15~B8: B14-SWCLK B11-SWDIO B10-MOSI0 B8-SCLK0
    PORTCON->SEL[4] = 0x00000000U; // C7~C0: C3-PWMP1-CH1N? 0x00003000U
    PORTCON->IE[0] = (1U << 3) | (1U << 4) | (1U << 5) | (1U << 6) | (1U << 8) | (1U << 11) | (1U << 14);
    PORTCON->IE[1] = (1U << 11) | (1U << 14);
    PORTCON->IE[2] = (1U << 2) | (1U << 5);
    PORTCON->PU[0] = (1U << 8) | (1U << 9) | (1U << 10) | (1U << 11) | (1U << 12) | (1U << 13);
    PORTCON->PU[1] = (1U << 11) | (1U << 15);
    PORTCON->PU[2] = 0;
    // PORTCON->PD[0] = 0;
    // PORTCON->PD[1] = 0;
    // PORTCON->PD[2] = 0;
    PORTCON->OD[0] = (1U << 10) | (1U << 11) | (1U << 12) | (1U << 13);
    PORTCON->OD[1] = (0U << 11) | (1U << 14) | (1U << 15); // SWD不可开漏
    PORTCON->OD[2] = (1U << 0) | (1U << 1) | (1U << 2);
    GPIOA->DIR = (1U << 7) | (1U << 10) | (1U << 11) | (1U << 12) | (1U << 13);
    GPIOB->DIR = (1U << 6) | (1U << 7) | (1U << 8) | (1U << 9) | (1U << 10) | (0U << 11) | (1U << 15);
    GPIOC->DIR = (1U << 0) | (1U << 1) | (1U << 2) | (1U << 3) | (1U << 4);

    // FLASH
    FLASH_Init();
        
    // PWM_PLUS0.CH0驱动屏幕背光
    PWM_PLUS0->CLKSRC = (FOSC / PWMP0_FREQ / PWMP0_PERIOD - 1) << 16; // PERDIV
    PWM_PLUS0->PERIOD = PWMP0_PERIOD - 1;
    PWM_PLUS0->CFG = (1U << 2) | (1U << 0); // COUNTER_REPEAT, COUNTER_EN
    // PWM_PLUS0->IE = (1U << 19);
    // NVIC_EnableIRQ(11);

    // Systick
    SysTick->VAL = 0;
    SysTick->LOAD = FOSC / TICK_FREQ - 1;
    SysTick->CTRL = (1U << 2) | (1U << 1) | (1U << 0); // CLK_SOURCE, IE, EN
}
void delay(uint32_t ms) {
    uint32_t tick_start = tick;
    while (tick - tick_start <= ms) ;
}
void delay_us(uint32_t us) {
    volatile uint32_t loops = us * 2;
    while (loops--) ;
}


// FLASH
static void FLASH_Init(void) {
    FLASH->CFG = 0; // 正常工作，读模式
    // FLASH->LOCK = 0x55; // 上电默认锁定
    while (FLASH->STATE & 1); // INIT_BUSY

    // 文档未记录的NVR区的校准数据，来自[DualTachyon逆向工程](https://github.com/DualTachyon/uv-k5-firmware)
    FLASH->CFG = (1U << 1); // FLASH->CFG |= (1U << 1); // NVR区
    // SYSCON->CHIP_ID[0] = *(volatile uint32_t*)0xF018;
    // SYSCON->CHIP_ID[1] = *(volatile uint32_t*)0xF01C;
    // SYSCON->CHIP_ID[2] = *(volatile uint32_t*)0xF020;
    // SYSCON->CHIP_ID[3] = *(volatile uint32_t*)0xF024;
    SYSCON->RC_FREQ_DELTA   = *(volatile uint32_t*)0x07C8;
    SYSCON->VREF_VOLT_DELTA = *(volatile uint32_t*)0x07C4;
    PMU->TRIM_LOCK   = 0xAA00;
    PMU->TRIM_POW[0] = *(volatile uint32_t*)0x07E4;
    PMU->TRIM_POW[1] = *(volatile uint32_t*)0x07E0;
    PMU->TRIM_RCHF   = *(volatile uint32_t*)0x07D8; // 0x20000160
    PMU->TRIM_RCLF   = *(volatile uint32_t*)0x07D4; // 0x8000000F
    PMU->TRIM_OPA    = *(volatile uint32_t*)0x07D0;
    PMU->TRIM_PLL    = *(volatile uint32_t*)0x07CC;
    PMU->TRIM_LOCK   = 0x0055;
    uint32_t adc_calib = *(volatile uint32_t*)0x07BC;
    ADC->CALIB_OFFSET  = (adc_calib & 0xFFFF) | (1U << 16);
    ADC->CALIB_KD      = (adc_calib >> 16) | (1U << 16);
    FLASH->CFG = 0; // FLASH->CFG &= ~(1U << 1); // MAIN区
}
void FLASH_Reboot(uint8_t toBootLoader) {
    uint8_t KB = toBootLoader ? 0 : 4;
    FLASH->MASK &= ~(1U << 2); // MASK_LOCK
    FLASH->MASK = (FLASH->MASK & ~0x03) | (KB / 2);
    FLASH->MASK |= (1U << 2);
    SCB->AIRCR = 0x05FA0004;
    for (;;) ;
}
void FLASH_Write(uint32_t addr, const void *buf) {
    DisableIRQ();
    uint32_t *data = (uint32_t*)buf; // buf必须4字节对齐，否则会导致卡死
    uint32_t flash_cfg = FLASH->CFG & ~0b11100; // 读操作
    addr &= ~(256 - 1); // 半扇区对齐
    addr /= 4; // 地址以字为单位
    GPIOC->DATA |= (1U << 3); // for debug

    while (FLASH->STATE & 2) ; // BUSY
    FLASH->ADDR = addr;
    FLASH->UNLOCK = 0xAA;
    if (addr % (512 / 4) == 0) {
        FLASH->CFG = flash_cfg | 0b01000; // 扇区擦操作
        FLASH->START = 1;
        while (FLASH->STATE & 2) ; // BUSY
    }
    FLASH->CFG = flash_cfg | 0b00100; // 编程操作
    FLASH->WDATA = *data++;
    FLASH->START = 1;
    uint32_t len = 256;
    while (len -= 4) {
        while (!(FLASH->STATE & 4)) ; // !PROGRAMMING
        FLASH->WDATA = *data++;
    }
    while (FLASH->STATE & 2) ; // BUSY

    FLASH->CFG = flash_cfg; // 读操作
    FLASH->LOCK = 0x55;
    GPIOC->DATA &= ~(1U << 3); // for debug
    EnableIRQ();
}


// GPIO
static uint32_t ReadA(uint8_t set) {
    // Col: 10 11 12 13  Row: 3 4 5 6
    GPIOA->DATA = (GPIOA->DATA &~ (0b1111U << 10)) | ((set & 0b1111U) << 10);
    delay(1);
    uint32_t ret = ~(GPIOA->DATA | ~(0b1111U << 3));
    return ret;
}
uint32_t KeyScan(void) {
    static const uint8_t keycodes[16] = {
        VK_M, VK_UP, VK_DN, VK_EXIT,
        VK_1, VK_2, VK_3, VK_STAR,
        VK_4, VK_5, VK_6, VK_0,
        VK_7, VK_8, VK_9, VK_F,
    };
    for (uint8_t col = 0; col < 4; col++) {
        uint32_t rd = ReadA(0b1111U ^ (1U << col));
        for (uint8_t row = 0; row < 4; row++) {
            if (rd & (1U << (3 + row))) {
                if (!ReadA(0b1111U)) {
                    return keycodes[4*row+col];
                } else {
                    return VK_SIDE1 + row;
                }
            }
        }
    }
    if ((UART1->IF & (1U << 5)) && !digitalRead(KEY_PTT)) return VK_PTT;
    return VK_NONE;
}

void __attribute__((naked)) SVCall_Handler(void) {
    asm("mrs r0, msp\n\tb SVCall_Handle");
}
void __attribute__((noinline, used)) SVCall_Handle(uint32_t *stack) {
    uint8_t m = ((uint8_t*)stack[6])[-2]; // svc_number
    uint32_t pin = m >> 3;
    m -= pin << 3;
    uint32_t port = m >> 1;
    uint32_t bitmask = 1U << pin;
    if (m & 1) {
        GPIO[port].DATA |= bitmask;
    } else {
        GPIO[port].DATA &= ~bitmask;
    }
    // stack[0] = !!(GPIO[port].DATA & bitmask); // Failed
}


// IIC
// EEPROM, BK1080: SCL=A10, SDA=A11
// BK4819: SCN=C0, SCL=C1, SDA=C2

static inline void SDA_1(void) { digitalWrite(IIC_SDA, 1); }
static inline void SDA_0(void) { digitalWrite(IIC_SDA, 0); }
static inline void SCL_1(void) { digitalWrite(IIC_SCL, 1); }
static inline void SCL_0(void) { digitalWrite(IIC_SCL, 0); }

#define SCL_MASK (1U << 10)
#define SDA_MASK (1U << 11)
uint32_t _IIC_Op(uint32_t wr_data, uint8_t op) {
    volatile uint32_t *dir = &GPIOA->DIR;
    uint32_t dir_shadow = *dir;
    if (op == 2) {
        SDA_1();
        SCL_1();
        SDA_0(); // SCL=1时SDA产生下降沿
        SCL_0();
        return 0;
    }
    if (op == 3) {
        SCL_0();
        SDA_0();
        SCL_1();
        SDA_1(); // SCL=1时SDA产生上升沿
        return 0;
    }
    if (op) *dir = dir_shadow ^= SDA_MASK; // In
    uint32_t rd_data = 0;
    for (int i = 8; --i >= 0;) {
        SCL_0();
        digitalWrite(IIC_SDA, !!(wr_data & (1U << i)));
        SCL_1();
        rd_data <<= 1;
        rd_data |= digitalRead(IIC_SDA);
    }
    SCL_0();
    *dir = dir_shadow ^= SDA_MASK;
    digitalWrite(IIC_SDA, !!wr_data);
    SCL_1();
    if (!op) {
        rd_data = digitalRead(IIC_SDA);
        *dir = dir_shadow ^= SDA_MASK;
    }
    SCL_0();
    return rd_data;
}

// EEPROM
void _EEPROM_Op(uint32_t addr, uint8_t *buf, uint32_t total, uint8_t isWrite) {
    // KeyScan_Disable();
    digitalWrite(LED_FLASH, 1);
    IIC_Stop();
    while (total > 0) {
        uint32_t len = (addr >= 1024/8*1024) ? (32 - addr % 32) : (256 - addr % 256);
        if (len > total) len = total;
        total -= len;

        IIC_Start();
        IIC_Write(0xA0 | (addr >> 16 << 1));
        IIC_Write(addr >> 8); // & 0xFF
        IIC_Write(addr); // & 0xFF
        if (isWrite) {
            addr += len;
            while (len--) IIC_Write(*buf++);
        } else {
            IIC_Start();
            IIC_Write(0xA1 | (addr >> 16 << 1));
            addr += len;
            while (--len) *buf++ = IIC_Read(0);
            *buf++ = IIC_Read(1);
        }
        IIC_Stop();
        if (isWrite) delay(10); // BL24C128A, BL24C512A: 3ms; BL24CM1A: 5ms; BL24CM2A: 8ms
    }
    digitalWrite(LED_FLASH, 0);
    // KeyScan_Enable();
}
