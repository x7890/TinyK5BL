#pragma once
#include <stdint.h>
// DP32G030 Registers
// By x7890

// Core
#define SysTick_BASE     0xE000E010U
#define NVIC_BASE        0xE000E100U
#define SCB_BASE         0xE000ED00U
// AHB总线外设
#define SYSCON_BASE      0x40000000U
#define PMU_BASE         0x40000800U
#define DMA_BASE         0x40001000U
#define CRC_BASE         0x40003000U
// APB1总线外设
#define GPIOA_BASE       0x40060000U
#define GPIOB_BASE       0x40060800U
#define GPIOC_BASE       0x40061000U
#define TIMER_BASE0_BASE 0x40064000U
#define TIMER_BASE1_BASE 0x40064800U
#define TIMER_BASE2_BASE 0x40065000U
#define TIMER_PLUS0_BASE 0x40067000U
#define TIMER_PLUS1_BASE 0x40067800U
#define RTC_BASE         0x40069000U
#define IWDT_BASE        0x4006A000U
#define WWDT_BASE        0x4006A800U
#define UART0_BASE       0x4006B000U
#define UART1_BASE       0x4006B800U
#define UART2_BASE       0x4006C000U
#define FLASH_CTRL_BASE  0x4006F000U
// APB2总线外设
#define PORTCON_BASE     0x400B0000U
#define PWM_BASE0_BASE   0x400B1000U
#define PWM_BASE1_BASE   0x400B1800U
#define PWM_PLUS0_BASE   0x400B4000U
#define PWM_PLUS1_BASE   0x400B4800U
#define SPI0_BASE        0x400B8000U
#define SPI1_BASE        0x400B8800U
#define IIC0_BASE        0x400B9000U
#define IIC1_BASE        0x400B9800U
#define SARADC_BASE      0x400BA000U
#define ADS128_BASE      0x400BD000U



#define EnableIRQ() asm volatile ("cpsie i":::"memory")
#define DisableIRQ() asm volatile ("cpsid i":::"memory")

#define SysTick ((volatile SysTick_TypeDef*)SysTick_BASE)
#define NVIC    ((volatile NVIC_TypeDef*)NVIC_BASE)
#define SCB     ((volatile SCB_TypeDef*)SCB_BASE)
#define NVIC_EnableIRQ(IRQn)  (NVIC->ISER[0] = (1U << IRQn))
#define NVIC_DisableIRQ(IRQn) (NVIC->ICER[0] = (1U << IRQn))
typedef struct {
    uint32_t CTRL, LOAD, VAL, CALIB;
} SysTick_TypeDef;
typedef struct {
    uint32_t ISER[32], ICER[32], ISPR[32], ICPR[32], IABR[64], IP[240];
} NVIC_TypeDef;
typedef struct {
    uint32_t CPUID, ICSR, dummy1;
    uint32_t AIRCR, SCR, CCR, dummy2;
    uint32_t SHP[2], SHCSR;
} SCB_TypeDef;


#define SYSCON ((volatile SYSCON_TypeDef*)SYSCON_BASE)
typedef struct {
    uint32_t CLK_SEL;
    uint32_t DIV_CLK_GATE;
    uint32_t DEV_CLK_GATE; // P83 各个外设时钟开关
    uint32_t dummy[1+4*6+2];
    uint32_t RC_FREQ_DELTA, VREF_VOLT_DELTA;
    uint32_t CHIP_ID[4];
} SYSCON_TypeDef;

#define PMU      ((volatile PMU_TypeDef*)PMU_BASE)
#define DATA_BAK ((volatile uint32_t*)(PMU_BASE+0x100))
typedef struct {
    uint32_t LPOW_MD;     // P65 用于进入低功耗模式
    uint32_t LPMD_WKEN;   // P65 低功耗模式唤醒使能
    uint32_t LPMD_WKST;   // P66 低功耗模式唤醒标志
    uint32_t CHIP_RST_ST; // P66 芯片复位标志
    uint32_t SRC_CFG;     // P67 时钟选择
    uint32_t dummy1[3];
    uint32_t TRIM_POW[4];
    uint32_t TRIM_RCHF, TRIM_RCLF, TRIM_OPA, TRIM_PLL;
    uint32_t dummy[4*4];
    uint32_t TRIM_LOCK;
} PMU_TypeDef;


#define PORTCON ((volatile PORTCON_TypeDef*)PORTCON_BASE)
typedef struct {
    uint32_t SEL[64]; // P96 A7~A0, A15~A8, B7~B0, B15~B8, C7~C0 功能选择
    uint32_t IE[64];  // A, B, C 输入使能
    uint32_t PU[64];  // A, B, C 上拉使能
    uint32_t PD[64];  // A, B, C 下拉使能
    uint32_t OD[64];  // A, B, C 开漏使能
    uint32_t WKE[64]; // A, B, C 唤醒使能
    uint32_t CFG[64]; // P109 配置: 输入迟滞 驱动能力
    uint32_t WKS[64]; // A, B, C 唤醒沿选择 0-下降沿 1-上升沿
} PORTCON_TypeDef;

#define GPIO    ((volatile GPIO_TypeDef*)GPIOA_BASE)
#define GPIOA   ((volatile GPIO_TypeDef*)GPIOA_BASE)
#define GPIOB   ((volatile GPIO_TypeDef*)GPIOB_BASE)
#define GPIOC   ((volatile GPIO_TypeDef*)GPIOC_BASE)
typedef struct {
    uint32_t DATA;        // 数据
    uint32_t DIR;         // 方向 0-输入 1-输出
    uint32_t INTLVLTRG;   // 0-沿检测 1-电平检测
    uint32_t INTBE;       // 0-单沿触发 1-双沿触发
    uint32_t INTRISEEN;   // 0-上升沿/高电平中断 1-下降沿/低电平中断
    uint32_t INTEN;       // 中断使能
    uint32_t INTRAWSTAUS; // 中断条件
    uint32_t INTSTAUS;    // 中断标志
    uint32_t INTCLR;      // 中断标志清除器
    uint32_t dummy[0x800 / 4 - 9];
} GPIO_TypeDef;


#define TIMER_BASE0 ((volatile TIMER_BASE_TypeDef*)TIMER_BASE0_BASE)
#define TIMER_BASE1 ((volatile TIMER_BASE_TypeDef*)TIMER_BASE1_BASE)
#define TIMER_PLUS0 ((volatile TIMER_PLUS_TypeDef*)TIMER_PLUS0_BASE)
#define TIMER_PLUS1 ((volatile TIMER_PLUS_TypeDef*)TIMER_PLUS1_BASE)
#define PWM_BASE0   ((volatile PWM_BASE_TypeDef*)PWM_BASE0_BASE)
#define PWM_BASE1   ((volatile PWM_BASE_TypeDef*)PWM_BASE1_BASE)
#define PWM_PLUS0   ((volatile PWM_PLUS_TypeDef*)PWM_PLUS0_BASE)
#define PWM_PLUS1   ((volatile PWM_PLUS_TypeDef*)PWM_PLUS1_BASE)
typedef struct {
    uint32_t EN, DIV, dummy1[2];
    uint32_t IE, IF, dummy2[2];
    uint32_t HIGH_LOAD, HIGH_CNT, dummy3[2];
    uint32_t LOW_LOAD, LOW_CNT, dummy4[2];
} TIMER_BASE_TypeDef;
typedef struct {
    uint32_t EN, DIV, CTR, dummy1;
    uint32_t IE, IF, dummy2[2];
    uint32_t HIGH_GOAL, HIGH_CNT, HIGH_CVAL, dummy3;
    uint32_t LOW_GOAL, LOW_CNT, LOW_CVAL, dummy4;
    uint32_t HALL_VAL;
} TIMER_PLUS_TypeDef;
typedef struct {
    uint32_t EN, DIV, CON, PERIOD;
    uint32_t IE, IF, CNT, dummy;
    uint32_t CH0_COMP, dummy0[3];
    uint32_t CH1_COMP, dummy1[3];
    uint32_t CH2_COMP, dummy2[3];
    uint32_t CH3_COMP, dummy3[3];
} PWM_BASE_TypeDef;
typedef struct {
    uint32_t CFG, GEN, CLKSRC, BRAKE_CFG;
    uint32_t MASK_LEV, dummy[2], PERIOD;
    uint32_t CH_COMP[4];
    uint32_t CH_DT[4];
    uint32_t TRIG_COMP, TRIG_CFG, dummy2[2+4];
    uint32_t IE, IF, dummy3[2+4];
    uint32_t dummy4, SWLOAD, MASK_EN, dummy5[1+4*5];
    uint32_t CNT_ST, BRAKE_ST;
} PWM_PLUS_TypeDef;


#define IWDT ((volatile WDT_TypeDef*)IWDT_BASE)
#define WWDT ((volatile WDT_TypeDef*)WWDT_BASE)
typedef struct {
    uint32_t LOAD;
    uint32_t VALUE; // WWDT only
    uint32_t CTRL;
    uint32_t IF;
    uint32_t FEED;
} WDT_TypeDef;

#define RTC ((volatile RTC_TypeDef*)RTC_BASE)
typedef struct {
    uint32_t CFG, IE, IF, dummy;
    uint32_t PRE, TR, DR, AR;
    uint32_t TSTR, TSDR, CNT, VALID;
} RTC_TypeDef;


#define UART0 ((volatile UART_TypeDef*)UART0_BASE)
#define UART1 ((volatile UART_TypeDef*)UART1_BASE)
#define UART2 ((volatile UART_TypeDef*)UART2_BASE)
typedef struct {
    uint32_t CTRL, BAUD, TDR, RDR;
    uint32_t IE, IF, FIFO, FC, RXTO;
} UART_TypeDef;

#define SPI0 ((volatile SPI_TypeDef*)SPI0_BASE)
#define SPI1 ((volatile SPI_TypeDef*)SPI0_BASE)
typedef struct {
    uint32_t CR, WDR, RDR, dummy, IE, IF, FIFOST;
} SPI_TypeDef;

#define IIC0 ((volatile IIC_TypeDef*)IIC0_BASE)
#define IIC1 ((volatile IIC_TypeDef*)IIC1_BASE)
typedef struct {
    uint32_t CCFG, CST, CTRANS;
    uint32_t RXDATA, TXDATA, IE, IF;
    uint32_t MCTRL, MSPC, dummy[2];
    uint32_t SCTRL, SADDR;
} IIC_TypeDef;


#define ADC ((volatile ADC_TypeDef*)SARADC_BASE)
typedef struct {
    uint32_t CFG, START, IE, IF;
    struct { uint32_t STAT, DATA; } CH[16];
    uint32_t dummy[4];
    uint32_t FIFO_STAT, FIFO_DATA, dummy2[2];
    uint32_t EXITRIG_SEL, dummy3[3+4*3];
    uint32_t CALIB_OFFSET, CALIB_KD;
} ADC_TypeDef;


#define FLASH ((volatile FLASH_TypeDef*)FLASH_CTRL_BASE)
typedef struct {
    uint32_t CFG, ADDR, WDATA, dummy;
    uint32_t START, STATE, LOCK, UNLOCK;
    uint32_t MASK, ERASETIME, PROGTIME;
} FLASH_TypeDef;


#define CRC ((volatile CRC_TypeDef*)CRC_BASE)
typedef struct {
    uint32_t CR, INITIAL, DATAIN, DATAOUT;
} CRC_TypeDef;

#define AES ((volatile AES_TypeDef*)ADS128_BASE)
typedef struct {
    uint32_t CR, SR, DINR, DOUTR, KEY[4], IVR[4];
} AES_TypeDef;

#define DMA    ((volatile DMA_TypeDef*)DMA_BASE)
typedef struct {
    uint32_t CTR, INTEN, INTST, dummy[61];
    struct { uint32_t CTR, MOD, MSADDR, MDADDR, ST, dummy[3]; } CH[4];
} DMA_TypeDef;
