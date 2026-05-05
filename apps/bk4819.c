#include "bk4819.h"
// By x7890

static void BK4819_Delay(void) { for (int i = 0; i < 4; i++) __asm__("nop"); }
uint16_t BK4819_WriteReg(uint8_t regId, uint16_t wr_data) {
    digitalWrite(BK4819_SCN, 0);
    for (int i = 7; i >= 0; i--) {
        digitalWrite(BK4819_SCK, 0); 
        digitalWrite(BK4819_SDA, !!(regId & (1U << i)));
        BK4819_Delay();
        digitalWrite(BK4819_SCK, 1); 
        BK4819_Delay();
    }
    uint16_t isRead = regId & (1U << 7);
    uint16_t rd_data = 0;
    if (isRead) pinModeToggle(BK4819_SDA);
    for (int i = 15; i >= 0; i--) {
        digitalWrite(BK4819_SCK, 0); 
        digitalWrite(BK4819_SDA, !!(wr_data & (1U << i)));
        BK4819_Delay();
        digitalWrite(BK4819_SCK, 1); 
        rd_data <<= 1;
        rd_data |= digitalRead(BK4819_SDA);
        BK4819_Delay();
    }
    if (isRead) pinModeToggle(BK4819_SDA);
    digitalWrite(BK4819_SCN, 1);
    digitalWrite(BK4819_SCK, 1);
    return rd_data;
}
void BK4819_ModifyReg(uint8_t regId, uint16_t clr, uint16_t set) {
    BK4819_WriteReg(regId, (BK4819_ReadReg(regId) &~ clr) | set);
}



void BK4819_Init(void) {
    // printf("%4X ", BK4819_ReadId())); // == 0x4819
    // printf("%4X %4X ", BK4819_ReadReg(0x71), BK4819_ReadReg(0x72)); // == 0x8517 0x2854

    BK4819_SoftReset(1); BK4819_SoftReset(0);

    BK4819_WriteReg(0x37, 0x1F0F); // 电压设置
    BK4819_WriteReg(0x36, 0x0022); // 增益设置
    BK4819_WriteReg(0x1F, 0x5454); // PLL配置
    BK4819_WriteReg(0x3E, 0xA037); // VCO最大频率设置
    
    BK4819_GPIO_Init();
    BK4819_SetRF(RX_ON);
    // BK4819_GPIO_RX(1);
    // BK4819_SetLED(LED_GREEN);

    // BK4819_WriteReg(0x3F, 0); // 清中断标志
}

void BK4819_DeInit(void) {
    BK4819_GPIO_Init();
    BK4819_SoftReset(1); BK4819_SoftReset(0);
}
