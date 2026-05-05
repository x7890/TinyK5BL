#pragma once
#include "core.h"
// By x7890

// 串口(UART1)
#define UART_BAUD  39053 // 串口波特率, 来自DualTachyon逆向工程
#define UART_BUFSZ 300
extern __attribute__((aligned(4))) uint8_t uart_buf[2][UART_BUFSZ]; // DMA收发缓冲区，必须位于RAM
#define rx_buf uart_buf[0]
#define tx_buf uart_buf[1]
#define rx_buf_u16 ((uint16_t*)rx_buf)
#define tx_buf_u16 ((uint16_t*)tx_buf)
#define rx_content (void*)(rx_buf+8)
#define tx_content (void*)(tx_buf+8)

void UART_Init(void);
void UART_Reply(uint16_t cmd, uint16_t len); // 将rx_content中长度为len的数据封装加密格式并发送
int UART_Pull(void); // 查询并解码数据, 放到tx_buf中, 返回值: 0, 无数据; >0, 有标准格式数据, 返回命令号; -1, CRC错误; -2, 有其他数据
