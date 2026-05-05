#pragma once
#include "apis.h"
// By x7890

// Common Functions
void BK4819_Init(void);
void BK4819_DeInit(void);
uint16_t BK4819_WriteReg(uint8_t regId, uint16_t wr_data);
void BK4819_ModifyReg(uint8_t regId, uint16_t clr, uint16_t set);
static inline uint16_t BK4819_ReadReg(uint8_t regId) { return BK4819_WriteReg(regId | (1U << 7), 0); }


static inline uint16_t BK4819_ReadId(void) { return BK4819_ReadReg(0x00); } // == 0x4819
static inline void BK4819_SoftReset(uint16_t reset) { BK4819_WriteReg(0x00, reset ? (1U << 15) : 0); }

typedef enum {
    IT_FSK_RX_SYNC_BIT = 1,
    IT_SQUELCH_LOST_BIT = 2,
    IT_SQUELCH_FOUND_BIT = 3,
    IT_VOX_LOST_BIT = 4,
    IT_VOX_FOUND_BIT = 5,
    IT_CTCSS_LOST_BIT = 6,
    IT_CTCSS_FOUND_BIT = 7,
    IT_CDCSS_LOST_BIT = 8,
    IT_CDCSS_FOUND_BIT = 9,
    IT_CTCSS_TAIL_FOUND_BIT = 10,
    IT_DTMF_FOUND_BIT = 11,
    IT_FSK_FIFO_ALMOST_FULL_BIT = 12,
    IT_FSK_RX_FINISHED_BIT = 13,
    IT_FSK_FIFO_ALMOST_EMPTY_BIT = 14,
    IT_FSK_TX_FINISHED_BIT = 15,
} BK4819_Interrupt_TypeDef;
static inline uint16_t BK4819_GetInterruptFlag(void) { return BK4819_ReadReg(0x02); }
static inline uint16_t BK4819_GetInterruptEnabledFlag(void) { return BK4819_ReadReg(0x3F); }
static inline void BK4819_SetInterruptEnabledFlag(uint16_t set) { BK4819_WriteReg(0x3F, set); }


static inline uint16_t BK4819_IsVoiceOperatedExchange(void) { return !!(BK4819_ReadReg(0x0C) & (1U << 2)); }
static inline uint16_t BK4819_IsSquelchd(void) { return !!(BK4819_ReadReg(0x0C) & (1U << 1)); }
static inline uint16_t BK4819_IsInterrupted(void) { return !!(BK4819_ReadReg(0x0C) & (1U << 0)); }

static inline uint16_t BK4819_IsFrequencyScanning(void) { return !!(BK4819_ReadReg(0x0D) & (1U << 15)); }
static inline uint32_t BK4819_GetScannedFrequency(void) { return (BK4819_ReadReg(0x0D) & 0x7FF) << 16 | BK4819_ReadReg(0x0E); } // 11位高+16位低，单位10Hz


static inline uint16_t BK4819_IsCompanderEnabled(void) { return !!(BK4819_ReadReg(0x31) & (1U << 3)); }
static inline void BK4819_SetCompanderEnabled(uint16_t ena) { BK4819_ModifyReg(0x31, 1U << 3, ena ? (1U << 3) : 0); }
static inline uint16_t BK4819_IsVoxEnabled(void) { return !!(BK4819_ReadReg(0x31) & (1U << 2)); }
static inline void BK4819_SetVoxEnabled(uint16_t ena) { BK4819_ModifyReg(0x31, 1U << 2, ena ? (1U << 2) : 0); }
static inline uint16_t BK4819_IsScrambleEnabled(void) { return !!(BK4819_ReadReg(0x31) & (1U << 1)); }
static inline void BK4819_SetScrambleEnabled(uint16_t ena) { BK4819_ModifyReg(0x31, 1U << 1, ena ? (1U << 1) : 0); }



// GPIO
typedef enum {
    GPIO_RX_EN = 6,
    GPIO_PA_EN = 5,
    GPIO_UHF_LNA = 3,
    GPIO_VHF_LNA = 2,
    GPIO_LED_RED = 1,
    GPIO_LED_GREEN = 0,
} _BK4819_GPIO_TypeDef; // 手册里的GPIO顺序是反的
static inline void BK4819_GPIO_Init(void) { BK4819_WriteReg(0x33, (0b10010000U << 8) | 0b0000000); }  // GPIO输出模式, GPIO输出值
static inline void BK4819_GPIO_RX(uint8_t ena) { BK4819_ModifyReg(0x33, (1U << GPIO_RX_EN), (ena << GPIO_RX_EN)); }

typedef enum {
    POWER_VCO = (1U << 15),
    POWER_TX_LINK = (1U << 14),
    POWER_RX_LINK = (0xFU << 10),
    POWER_AF_DAC = (1U << 9),
    POWER_DISC = (1U << 8),
    POWER_PLL = (0xFU << 4),
    POWER_PA = (1U << 3),
    POWER_MIC = (1U << 2),
    POWER_TX = (1U << 1),
    POWER_RX = (1U << 0),
} _BK4819_Power_TypeDef;
typedef enum {
    RF_DISABLE = 0,
    TX_ON = 1,
    RX_ON = 2,
    UHF_ON = 4,
    VHF_ON = 8,
} BK4819_RF_Mode_TypeDef;
static inline void BK4819_SetRF(BK4819_RF_Mode_TypeDef rf) {
    uint16_t reg33 = 0, reg30 = 0;
    if (rf & TX_ON) {
        reg33 = 1U << GPIO_PA_EN;
        reg30 = POWER_VCO | POWER_TX_LINK | POWER_AF_DAC | POWER_DISC | POWER_PLL | POWER_PA | POWER_TX;
    } else if (rf & RX_ON) {
        reg33 = 1U << GPIO_RX_EN;
        if (rf & UHF_ON) reg33 |= 1U << GPIO_UHF_LNA;
        if (rf & VHF_ON) reg33 |= 1U << GPIO_VHF_LNA;
        if (rf & (UHF_ON | VHF_ON)) reg30 = POWER_VCO | POWER_RX_LINK | POWER_AF_DAC | POWER_DISC | POWER_PLL | POWER_RX;
    }
    BK4819_ModifyReg(0x33, (1U << GPIO_RX_EN) | (1U << GPIO_PA_EN) | (1U << GPIO_UHF_LNA) | (1U << GPIO_VHF_LNA), reg33);
    BK4819_WriteReg(0x30, 0);
    BK4819_WriteReg(0x30, reg30);
}

typedef enum {
    LED_NONE = 0,
    LED_GREEN = 1,
    LED_RED = 2,
    LED_YELLOW = 3,
} BK4819_LED_TypeDef;
static inline void BK4819_SetLED(BK4819_LED_TypeDef led) {
    // 0-关闭 1-绿色 2-红色 3-红绿
    BK4819_ModifyReg(0x33, (1U << GPIO_LED_GREEN) | (1U << GPIO_LED_RED),
        (!!(led & LED_GREEN) << GPIO_LED_GREEN) | (!!(led & LED_RED) << GPIO_LED_RED));
}


typedef union {
    struct {
        uint16_t Gain2      :3; // 0~7 = min~max
        uint16_t Gain1      :3; // 0~7 = min~max
        uint16_t Reserved   :1;
        uint16_t Enable     :1;
        uint16_t Bias       :8; // 0x00~0xFF = 0~3.2V
    };
    uint16_t value;
} BK4819_PA_Bias_TypeDef;
static inline void BK4819_SetPaBias(BK4819_PA_Bias_TypeDef pa_bias) { BK4819_WriteReg(0x36, pa_bias.value); }

typedef union {
    struct {
        uint16_t PGA_Gain   :3; // 0~7 = -33, -27, -21, -15, -9, -6, -3, 0 dB
        uint16_t Mixer_Gain :2; // 0~3 = -8, -6, -3, 0 dB
        uint16_t LNA_Gain1  :3; // 0~7 = -24, -19, -13, -9, -6, -4, -2, 0 dB
        uint16_t LNA_Gain2  :2; // 0~3 = -19, -16, -11, 0 dB
        uint16_t Reserved   :6;
    };
    uint16_t value;
} BK4819_AGC_TypeDef;
// table[0~4]
static inline BK4819_AGC_TypeDef BK4819_GetAgc(uint8_t id) { return (BK4819_AGC_TypeDef){ .value = BK4819_ReadReg(0x10 + id) }; }
static inline void BK4819_SetAgc(uint8_t id, BK4819_AGC_TypeDef agc) { BK4819_WriteReg(0x10 + id, agc.value); }
 // 3, 2, 1, 0, -1 = Fixed table[0~4]; 4 = Auto
static inline void BK4819_SetAgcFixIndex(int8_t id) {
    BK4819_ModifyReg(0x7E, (1U << 15) | (0b111U << 12), ((id < 4) ? (1U << 15) : 0) | ((id & 0b111U) << 12));
}

static inline uint16_t BK4819_IsMicPgaEnabled(void) { return !(BK4819_ReadReg(0x19) & (1U << 15)); }
static inline void BK4819_SetMicPgaEnabled(uint16_t ena) { BK4819_WriteReg(0x19, ena ? 0 : (1U << 15)); }

static inline void BK4819_SetMicSensitivity(uint16_t sensitivity) { BK4819_ModifyReg(0x7D, 0b11111, sensitivity & 0b11111); } // 0x00~0x1F = min~max, 0.5dB/step

typedef union {
    struct {
        uint16_t DAC_Gain   :4; // 0~15 = min~max, ~2dB/step
        uint16_t AF_Gain2   :6; // 0=mute, -26dB~5.5dB, 0.5dB/step
        uint16_t AF_Gain1   :2; // 0~3 = 0, -6, -12, -18 dB
        uint16_t Reserved   :4;
    };
    uint16_t value;
} BK4819_AF_Gain_TypeDef;
static inline void BK4819_SetAfGain(BK4819_AF_Gain_TypeDef agc) { BK4819_WriteReg(0x48, agc.value); }



// Unit: Hz
static inline void BK4819_SetFreq(uint32_t freq) {
    freq /= 10;
    BK4819_WriteReg(0x39, freq >> 16);
    BK4819_WriteReg(0x38, freq & 0xFFFFU);
    uint16_t reg30 = BK4819_ReadReg(0x30);
    BK4819_WriteReg(0x30, 0);
    BK4819_WriteReg(0x30, reg30);
}
static inline uint32_t BK4819_GetFreq(void) { return ((BK4819_ReadReg(0x39) << 16) | BK4819_ReadReg(0x38)) * 10; }



// Bandwidths

// ?
// default = 0x2aab (~8.46 kHz, max)
static inline void BK4819_SetIfBandwidth(uint16_t if_val) { BK4819_WriteReg(0x3D, if_val); }

// 0: 1.7 kHz
// 1: 2   kHz
// 2: 2.5 kHz
// 3: 3   kHz
// 4: 3.75kHz
// 5: 4   kHz
// 6: 4.25kHz
// 7: 4.5 kHz
// 8-15: bw *= 2
static inline void BK4819_SetRfBandwidth(uint8_t bw) { BK4819_ModifyReg(0x43, 0x07 << 12, (bw & 0x07) << 12); }
static inline void BK4819_SetRfWeakBandwidth(uint8_t bw) { BK4819_ModifyReg(0x43, 0x07 << 9, (bw & 0x07) << 9); }

// 0: 12.5 kHz
// 1: 6.25 kHz
// 2: 25/20kHz
static inline void BK4819_SetBwMode(uint8_t mode) { BK4819_ModifyReg(0x43, 0x3 << 4, (mode & 0x03) << 4); }


typedef enum {
    AF_BYPASS_TX_FILTER = 1,
    AF_MUTE = (0U << 8),
    AF_FM = (1U << 8),
    AF_RX_TONE = (2U << 8),
    AF_TX_BEEP = (3U << 8),
    AF_USB = (5U << 8),
    AF_AM = (7U << 8),
} BK4819_AF_Mode_TypeDef;
static inline void BK4819_SetAfOutput(uint16_t af_mode) { BK4819_WriteReg(0x47, (6U << 12) | af_mode | (1U << 6)); } // Undocumented

// 9 bit, [rssi/2 - 160] = dBm
static inline uint16_t BK4819_GetRssi(void) { return BK4819_ReadReg(0x67); } 

static inline uint16_t BK4819_GetGlitchIndicator(void) { return BK4819_ReadReg(0x63) & 0xFFU; }
static inline uint16_t BK4819_GetVoiceAmplitudeOut(void) { return BK4819_ReadReg(0x64); }
static inline uint16_t BK4819_GetNoiceIndicator(void) { return BK4819_ReadReg(0x65) & 0x7FU; }
