#include "uart.h"
// By x7890

__attribute__((aligned(4))) uint8_t uart_buf[2][UART_BUFSZ];
typedef __attribute__((aligned(4))) uint8_t aligned_uint8_t;

void UART_Init(void) {
    uint32_t fosc_delta = SYSCON->RC_FREQ_DELTA;
    uint32_t delta = (fosc_delta & ((1U << 31) - 1)) >> 11;
    uint32_t fosc = (fosc_delta & (1U << 31)) ? (FOSC + delta) : (FOSC - delta);
    uint32_t baud = 0;
    while (fosc >= UART_BAUD) {
        fosc -= UART_BAUD;
        baud++;
    }
    UART1->CTRL = 0x0;
    UART1->BAUD = baud;
    // UART1->IE = (1U << 5); // RXTO
    UART1->FIFO = 0b11111111U; // TF_LEVEL=7, RF_LEVEL=7
    UART1->RXTO = 4; // 接收超时设为若干个数据时长
    UART1->CTRL = 0b11110U; // TXDMAEN, RXDMAEN, TXEN, RXEN

    DMA->CTR = 0;
    DMA->CH[0].MOD =  (0b000 << 11) // Dest: RAM
                    | (0b00  << 9)  // 8bit
                    | (0b1   << 8)  // 地址递增
                    | (0b010 << 3)  // Src: UART1_RX
                    | (0b00  << 1)  // 8bit
                    | (0b0   << 0); // 地址不变
    DMA->CH[0].MSADDR = (uint32_t)&UART1->RDR;
    DMA->CH[0].MDADDR = (uint32_t)rx_buf;
    DMA->CH[0].CTR = (0U << 13) | ((UART_BUFSZ - 1) << 1) | 1; // NO-LOOP, LENGTH-1, CH_EN
    DMA->CTR = 1;

    UART1->CTRL |= 1; // UARTEN
    // NVIC_EnableIRQ(14); // UART1
}


static uint16_t UART_Xor(aligned_uint8_t *buf) {
    static const uint8_t keys[16] = {
        0x16, 0x6c, 0x14, 0xe6, 0x2e, 0x91, 0x0d, 0x40,
        0x21, 0x35, 0xd5, 0x40, 0x13, 0x03, 0xe9, 0x80
    };
    uint16_t payload_len = buf[2] | (buf[3] << 8);
    for (uint16_t i = 0; i < payload_len+2; i++) {
        buf[4+i] ^= keys[i%16];
    }
    return payload_len;
}
static uint16_t UART_CRC(const aligned_uint8_t *buf) {
    uint16_t payload_len = buf[2] | (buf[3] << 8);
    CRC->CR = (0b10U << 7) | (1U << 0); // 启用CRC
    CRC->INITIAL = 0;
    for (uint16_t i = 0; i < payload_len; i++) {
        CRC->DATAIN = buf[4+i];
    }
    return CRC->DATAOUT;
}


static void UART_WaitCanSend(void) {
    while ((UART1->IF & (1U << 16))) ; // wait until TX_BUSY = 0, 上一批数据全部发送完
    delay(1);
}
static void UART_Send(uint16_t len) {
     // 直接发送tx_buf中的数据，长度为len；需提前等待串口发送完毕
    DMA->CH[1].MOD =  (0b010 << 11) // Dest: UART1_TX
                    | (0b00  << 9)  // 8bit
                    | (0b0   << 8)  // 地址不变
                    | (0b000 << 3)  // Src: RAM
                    | (0b00  << 1)  // 8bit
                    | (0b1   << 0); // 地址递增
    DMA->CH[1].MSADDR = (uint32_t)tx_buf; // 必须是RAM，不可以是FLASH中的字符串
    DMA->CH[1].MDADDR = (uint32_t)&UART1->TDR;
    DMA->CH[1].CTR = (0U << 13) | ((len - 1) << 1) | 1;
    DMA->CH[1].CTR |= (1U << 16);
}
void UART_Reply(uint16_t cmd, uint16_t len) {
    UART_WaitCanSend();
    tx_buf_u16[0] = 0xCDAB;
    tx_buf_u16[1] = len+4;
    tx_buf_u16[2] = cmd;
    tx_buf_u16[3] = len;
    uint16_t crc = 0xFFFF; // UART_CRC(tx_buf);
    tx_buf_u16[4+len/2+0] = crc;
    tx_buf_u16[4+len/2+1] = 0xBADC;
    UART_Xor(tx_buf);
    UART_Send(8+len+4);
}


int UART_Pull(void) {
    if (!(UART1->IF & (1U << 5))) return 0; // !RXTO
    uint16_t rx_len = DMA->CH[0].ST & ((1U << 12) - 1);
    DMA->CH[0].CTR &= ~0x1;
    DMA->CH[0].CTR = (0U << 13) | ((UART_BUFSZ - 1) << 1) | 1;
    UART1->IF |= (1U << 5); // 需要写1清零
    if (rx_buf[0] == 0xAB && rx_buf[1] == 0xCD &&
        rx_buf[rx_len-2] == 0xDC && rx_buf[rx_len-1] == 0xBA) {
        uint16_t payload_len = UART_Xor(rx_buf);
        uint16_t crcCalced = UART_CRC(rx_buf);
        uint16_t crcReceivd = rx_buf[4+payload_len+0] | (rx_buf[4+payload_len+1] << 8);
        uint16_t cmd = rx_buf[4] | (rx_buf[5] << 8);
        // uint16_t len = rx_buf[6] | (rx_buf[7] << 8);
        uint8_t correct = crcCalced == crcReceivd; // && 4+(4+len+2)+2 == rx_len;
        return correct ? cmd : -1;
    } else {
        return -2; // 其他数据
    }
}
