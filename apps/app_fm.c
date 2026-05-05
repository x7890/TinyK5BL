#include "apis.h"
#include "bk4819.h"
#include "printf.h"
// By x7890


#define BK1080_ADDR 0x80
static void BK1080_WriteReg(uint8_t regId, uint16_t data) {
    I2C_Stop();
    I2C_Start();
    I2C_Write(BK1080_ADDR);
    I2C_Write(regId << 1 | 0);
    I2C_Write(data >> 8);
    I2C_Write(data & 0xFF);
    I2C_Stop();
}
static uint16_t BK1080_ReadReg(uint8_t regId) {
    I2C_Stop();
    I2C_Start();
    I2C_Write(BK1080_ADDR);
    I2C_Write(regId << 1 | 1);
    uint16_t data = (uint16_t)I2C_Read(0) << 8 | I2C_Read(1);
    I2C_Stop();
    return data;
}
static void BK1080_ModifyReg(uint8_t regId, uint16_t clr, uint16_t set) {
    BK1080_WriteReg(regId, (BK1080_ReadReg(regId) &~ clr) | set);
}


// Reg02
static void BK1080_SetEnable(uint16_t enable) { BK1080_ModifyReg(2, (1U << 0) | (1U << 6), (enable << 0) | (!enable << 6)); }
static void BK1080_SetSoftMute(uint16_t mute) { BK1080_ModifyReg(2, (1U << 15), (!mute << 15)); }
static void BK1080_SetMute(uint16_t mute) { BK1080_ModifyReg(2, (1U << 14), (mute << 14)); }
static void BK1080_Seek(uint16_t up) { BK1080_ModifyReg(2, (1U << 9), (up << 9) | (1U << 8)); }
static void BK1080_StopSeek(void) { BK1080_ModifyReg(2, (1U << 8), 0); }
// Reg03
static void BK1080_Tune(void) { BK1080_ModifyReg(3, 0, (1U << 15)); }
static void BK1080_StopTune(void) { BK1080_ModifyReg(3, (1U << 15), 0); }
static void BK1080_SetChannel(uint32_t channel) { BK1080_WriteReg(3, (channel & 0x3FFU)); } // channel[9:0]
static void BK1080_TuneChannel(uint32_t channel) { BK1080_WriteReg(3, (channel & 0x3FFU)), BK1080_WriteReg(3, (channel & 0x3FFU) | (1U << 15)); }
static uint16_t BK1080_GetSetChannel(void) { return BK1080_ReadReg(3) & 0x3FFU; }
// Reg05
static void BK1080_SetSeekThre(uint16_t thre) { BK1080_ModifyReg(5, (0xFFU << 8), (thre << 8)); }
static void BK1080_SetBand(uint16_t band) { BK1080_ModifyReg(5, (0b11U << 6), (band << 6)); } // 0: 87.5~108; 1: 76~108; 2: 76~90; 3: 64~76
static void BK1080_SetSpace(uint16_t space) { BK1080_ModifyReg(5, (0b11U << 4), (space << 4)); } // 0: 200kHz; 1: 100kHz; 2: 50kHz
static void BK1080_SetVolume(uint16_t vol) { BK1080_ModifyReg(5, 0b1111U, vol); } // 0~15
// Reg06
static void BK1080_SetSeekSNR(uint16_t snr) { BK1080_ModifyReg(6, (0b1111U << 4), (snr << 4)); }
// Reg07
static int16_t BK1080_GetFreqdeviation(void) { return (int16_t)BK1080_ReadReg(7) >> 4; }
static uint16_t BK1080_GetSNR(void) { return BK1080_ReadReg(7) & 0xF; }

// Reg10
static uint16_t BK1080_IsSeekTuneCompleted(void) { return !!(BK1080_ReadReg(10) & (1U << 14)); }
static uint16_t BK1080_IsSeekSuccessful(void) { return !!(BK1080_ReadReg(10) & (1U << 13)); }
static uint16_t BK1080_IsAfcRailed(void) { return !!(BK1080_ReadReg(10) & (1U << 12)); }
static uint16_t BK1080_GetRSSI(void) { return BK1080_ReadReg(10) & 0xFF; }
// Reg11
static uint16_t BK1080_GetTunedChannel(void) { return BK1080_ReadReg(11) & 0x3FFU; }


// 额外的寄存器初始化数据，来自[DualTachyon逆向工程](https://github.com/DualTachyon/uv-k5-firmware)
static const uint16_t BK1080_Internal[] = {
    0xCE00, // 0x0C  1100111000000000
    0x0000, // 0x0D
    0x0000, // 0x0E
    0x1000, // 0x0F  1000000000000000
    0x3197, // 0x10  0011000110010111
    0x0000, // 0x11
    0x13FF, // 0x12  0001001111111111
    0x9852, // 0x13  1001100001010010
    0x0000, // 0x14
    0x0000, // 0x15
    0x0008, // 0x16
    0x0000, // 0x17
    0x51E1, // 0x18  0101000111100001
    0xA8BC, // 0x19  1010100010111100
    0x2645, // 0x1A  0010011001000101
    0x00E4, // 0x1B  0000000011100100
    0x1CD8, // 0x1C  0001110011011000
    0x3A50, // 0x1D  0011101001010000
    0xEAE0, // 0x1E  1110101011100000
    0x3000, // 0x1F  0011000000000000
    0x0200, // 0x20  0010000000000000
    0x0000  // 0x21
};


#define CH_START_KHZ 87500
#define CH_STOP_KHZ 110000
// #define CH_STOP_KHZ 109500
#define CH_SPACE_KHZ 100
#define CH_STEP_SMALL 1
#define CH_STEP_LARGE 10
#define CH_END ((CH_STOP_KHZ - CH_START_KHZ) / CH_SPACE_KHZ)
static void BK1080_Init(void) {
    digitalWrite(BK1080_PWR, 0);
    BK1080_SetEnable(1); // ENABLE
    BK1080_SetMute(0);
    BK1080_SetSoftMute(0);
    BK1080_SetBand(0); // 87.5~108
    BK1080_SetSpace(1); // 100kHz
    BK1080_SetVolume(15); // Max
    BK1080_SetSeekSNR(2);

    // 内部寄存器，包括设置外部晶振频率
    for (uint16_t i = 0; i < sizeof(BK1080_Internal)/sizeof(BK1080_Internal[0]); i++) {
        BK1080_WriteReg(0x0C+i, BK1080_Internal[i]);
    }
    BK1080_WriteReg(0x19, 0xA83C);
    BK1080_WriteReg(0x19, 0xA8BC);
}
static void BK1080_DeInit(void) {
    BK1080_SetEnable(0);
    digitalWrite(BK1080_PWR, 1);
}
static void BK1080_AddChannel(int add) {
    int channel = add + BK1080_GetTunedChannel();
    if (channel < 0) channel = CH_END;
    if (channel > CH_END) channel = 0;
    BK1080_SetChannel(channel);
}

void App_Help(void) {
    int n = 0;
    puts("\f\v\206FM RADIO HELP\206\v");
    LCD_Goto(++n, 0); puts("1/7   +/- 0.1 MHz");
    LCD_Goto(++n, 0); puts("2/8   +/- 1.0 MHz");
    LCD_Goto(++n, 0); puts("^/v   Seek Up/Down");
    LCD_Goto(++n, 0); puts("M     Tune");
    LCD_Goto(++n, 0); puts("SIDE1 Toggle Speaker");
    LCD_Goto(++n, 0); puts("SIDE2 Toggle BackLight");
    LCD_Goto(++n, 0); puts("EXIT  Return");
    while (KeyScan() != VK_NONE) delay(10);
    while (KeyScan() == VK_NONE);
    puts("\f\v\210FM RADIO\210\v");
}

int freq_100Hz = CH_START_KHZ * 10; // 全局变量可以保存

int main(void) {
    BK4819_Init();
    BK1080_Init();
    Speaker_Enable();
    puts("\f\v\210FM RADIO\210\v");

    uint8_t stc = 0;
    uint8_t key = VK_NONE;
    BK1080_TuneChannel((freq_100Hz / 10 - CH_START_KHZ) / CH_SPACE_KHZ);
    for (;;) {
        if (key == VK_NONE) {
            key = KeyScan();
            switch (key) {
                case VK_1: BK1080_AddChannel(+CH_STEP_SMALL); BK1080_Tune(); break;
                case VK_7: BK1080_AddChannel(-CH_STEP_SMALL); BK1080_Tune(); break;
                case VK_2: BK1080_AddChannel(+CH_STEP_LARGE); BK1080_Tune(); break;
                case VK_8: BK1080_AddChannel(-CH_STEP_LARGE); BK1080_Tune(); break;
                case VK_M: BK1080_TuneChannel((freq_100Hz / 10 - CH_START_KHZ) / CH_SPACE_KHZ); break;
                case VK_UP: BK1080_AddChannel(0); BK1080_Seek(1); break;
                case VK_DN: BK1080_AddChannel(0); BK1080_Seek(0); break;
                case VK_SIDE1: Speaker_Toggle(); break;
                case VK_SIDE2: Backlight_Toggle(); break;
                case VK_EXIT: BK1080_StopSeek(); goto exit; // EXIT
                case VK_F: App_Help(); break;
            }
        } else {
            delay(10);
            key = KeyScan();
        }

        EVERY_MS(300,
            stc = BK1080_IsSeekTuneCompleted();
            freq_100Hz = (CH_START_KHZ + BK1080_GetTunedChannel() * CH_SPACE_KHZ) * 10 + BK1080_GetFreqdeviation() * 148 / 100;
            LCD_Goto(2, 0); printf("  %.4d MHz %s", freq_100Hz, stc ? "TUNING" : "       ");
            LCD_Goto(3, 0); printf("  SNR=%d RSSI=%d dBuV    ", BK1080_GetSNR(), BK1080_GetRSSI());
            if (stc) {
                BK1080_StopTune();
                BK1080_StopSeek();
                BK4819_SetLED(LED_GREEN);
            } else {
                BK4819_SetLED(LED_NONE);
            }
        );
        EVERY_MS(200,
            // 上半刻度
            LCD_Goto(4, 0);
            int id = freq_100Hz / 1000 - 870; // 87.0M~111.0M -> 0~240 (中间值99.0M -> 120)
            int id_start = CH_START_KHZ/100 - 870;
            for (int i = 0-2; i <= 120+2; i++) {
                uint8_t cur = 0;
                if (i >= id_start-1 && i <= 120+1 && id <= 120 && i >= id-1 && i <= id+1) cur |= (1U << 0);
                if (i >= id_start && i <= 120 && id == i) cur |= (1U << 1);
                if (i >= id_start && i <= 120 && (i - 30) % 50 == 0) cur |= (1U << 3);
                if (i >= id_start && i <= 120 && (i - 30) % 10 == 0) cur |= (1U << 4);
                if (i >= id_start && i <= 120 && (i - 30) % 5 == 0) cur |= (1U << 5);
                if (i >= id_start && i <= 120) cur |= (1U << 6);
                LCD_Send(cur);
            }
            LCD_Goto(5, 3); puts("87   90        95      99");

            // 下半刻度
            LCD_Goto(6, 0);
            id -= 120;
            int id_stop = CH_STOP_KHZ/100 - 990;
            // int id_stop = 1100 - 990;
            for (int i = 0-2; i <= 125+2; i++) { // start-5
                uint8_t cur = 0;
                if (i >= 0-1 && i <= id_stop+1 && id >= 0 && i >= id-1 && i <= id+1) cur |= (1U << 0);
                if (i >= 0 && i <= id_stop && id == i) cur |= (1U << 1);
                if (i >= 0 && i <= id_stop && (i - 10) % 50 == 0) cur |= (1U << 3);
                if (i >= 0 && i <= id_stop && (i - 10) % 10 == 0) cur |= (1U << 4);
                if (i >= 0 && i <= id_stop && (i - 10) % 5 == 0) cur |= (1U << 5);
                if (i >= 0 && i <= id_stop) cur |= (1U << 6);
                LCD_Send(cur);
            }
            LCD_Goto(7, 0); puts(" 100       105       110"); // bug: 108以上和88以下的没画出来
        );

    }
exit:
    BK4819_SetRF(RF_DISABLE);
    BK1080_DeInit();
    BK4819_DeInit();
    Speaker_Disable();
    while (KeyScan() != VK_NONE) delay(10);
    return 0;
}
