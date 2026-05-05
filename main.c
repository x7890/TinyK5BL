#include "core.h"
#include "lcd.h"
#include "uart.h"
// By x7890

#ifndef VERSION
#define VERSION "0.0.0"
#endif
__attribute__((section(".version"), used))
static const char version[4*7] = "\r\nV" VERSION " By x7890\r\n";

static uint8_t mask;
static uint8_t handshaked = 0;

static void ShowHelp(void) {
    puts("\f\vTiny BL V" VERSION " by x7890\v");
    while (!digitalRead(KEY_PTT)) delay(50); // 等待PTT松开，再显示剩余内容
    puts("\0021-6/7-9: 60K/8K APP");
    puts("\003^: SAVE\203v: LOAD");
    if (mask) puts("\004M: INSTALL");
}

static void RunSmallApp(void) {
    extern uint8_t _apis;
    *(uint32_t*)(0x20000000U) = (uint32_t)&_apis;
    int (*appmain)(void) = (void*)(*(const uint32_t*)0x20000004U);
    appmain();
    ShowHelp();
}

static void ShowProgress(const char *pref, uint8_t curr, uint8_t total) {
    puts(pref);
    putch(' ');
    puthex(curr+1);
    putch('/');
    puthex(total);
}

static void UART_RX_Check(void) {
    int cmd = UART_Pull();
    if (cmd > 0) {
        switch (cmd) {
            case 0x0530: { // BootLoader握手，接收版本号
                handshaked = 1;
                break;
            }
            case 0x0514: { // 获取版本号
                memset(tx_content, 0, 32);
                memcpy(tx_content, version+2, 6);
                UART_Reply(0x0515, 32);
                break;
            }
            case 0x05DD: { // 重启
                FLASH_Reboot(1); // To BootLoader
                break;
            }

            case 0x052B:   // 读EEPROM, LOSEHU大容量协议
            case 0x051B: { // 读EEPROM
                struct {
                    uint16_t addr, len;
                    uint32_t timestamp;
                    uint16_t lenH;
                } *query = rx_content;
                struct {
                    uint16_t addr, len;
                    uint8_t buf[];
                } *reply = tx_content;
                uint32_t addr = query->addr;
                if (cmd == 0x052B) addr = (addr << 16) | query->lenH;
                reply->addr = query->addr;
                reply->len = query->len;
                EEPROM_Read(addr, reply->buf, reply->len);
                UART_Reply(0x051C, reply->len+4);
                break;
            }
            case 0x0538:   // 写EEPROM, LOSEHU大容量协议
            case 0x051D: { // 写EEPROM
                struct {
                    uint16_t addr, len;
                    uint32_t timestamp;
                    uint16_t lenH; // or data
                } *query = rx_content;
                struct {
                    uint16_t addr;
                } *reply = tx_content;
                uint32_t addr = query->addr;
                uint8_t *data = (uint8_t*)&(query->lenH);
                if (cmd == 0x0538) { addr = (addr << 16) | query->lenH; data += 2; query->len -= 2; }
                reply->addr = query->addr;
                EEPROM_Write(addr, data, query->len);
                UART_Reply(0x051E, 2);
                break;
            }

            case 0x051A: { // 读FLASH/RAM，x7890
                struct {
                    uint32_t addr;
                    uint16_t readLen;
                } *query = rx_content;
                memcpy(tx_content, (const void *)(query->addr), query->readLen);
                UART_Reply(0x0519, query->readLen);
                break;
            }
            case 0x0519: { // 写FLASH/RAM
                if (mask) break; // 只有BootLoader下才允许写FLASH
                struct {
                    uint32_t timestamp;
                    uint16_t addr, addrMax;
                    uint32_t flashLen;
                    uint8_t data[];
                } *query = rx_content;
                handshaked = 1;
                ShowProgress("\006RECV", query->addr, query->addrMax);
                if (query->addr <= 255) {
                    // 写FLASH, addr < 256
                    uint8_t offset = (4 - mask) * 4; // 1KB为4个半扇区(256B)
                    FLASH_Write((uint32_t)(query->addr+offset)*256, &query->data[0]); // 小于256时，当作256写入
                } else {
                    // 写RAM, addr > 256
                    uint32_t read_addr = (query->addr-256)*256 + 0x20000000;
                    memcpy((void*)read_addr, &query->data[0], 256);
                }
                struct {
                    uint32_t timestamp, addr;
                } *reply = tx_content;
                reply->timestamp = query->timestamp;
                reply->addr = query->addr;
                UART_Reply(0x051A, sizeof(*reply));
                if (query->addr + 1 == query->addrMax) {
                    delay(100);
                    if (query->addr <= 255) {
                        FLASH_Reboot(0); // To User
                    } else {
                        RunSmallApp();
                    }
                }
                break;
            }
        }
    }
}

static void Transfer(uint8_t id, uint8_t isLoad) {
    static const uint8_t addrs[9] = { 0x44, 0x53, 0x62, 0x71,  0x20, 0x2F,  0x3E, 0x40, 0x42 };
    uint32_t addr = (uint32_t)addrs[id-1] * 0x1000;
    uint32_t n = ((id <= 6) ? 1024*60 : 1024*8) / 256;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t buf[256] __attribute__((aligned(4)));
        uint8_t *mem = (id <= 6) ? buf : (uint8_t*)(0x20000000U+256*i);
        if (isLoad) {
            EEPROM_Read(addr+256*i, mem, 256);
            if (id <= 6) FLASH_Write(0x1000+256*i, mem);
        } else {
            if (id <= 6) FLASH_Read(0x1000+256*i, mem, 256);
            EEPROM_Write(addr+256*i, mem, 256);
        }
        ShowProgress(isLoad ? "\006LOAD" : "\006SAVE", i, n);
    }
    if (isLoad) {
        if (id <= 6) {
            FLASH_Reboot(0); // To User
        } else {
            RunSmallApp();
        }
    }
}

int main(void) {
    System_Init();
    delay(200); // 等待串口模块上电(如有外接)，防止误认为PTT按键按下
    mask = FLASH_GetMask_KB();
    if (!mask && digitalRead(KEY_PTT)) FLASH_Reboot(0); // To User
    LCD_Init(40);
    Backlight_SetBrightness(50);
    Backlight_Enable();

    ShowHelp();
    UART_Init();

    uint8_t selected = 0;
    for (;;) {
        uint8_t key = KeyScan();
        if (key != VK_NONE) {
            if (key <= VK_EXIT) {
                selected = key;
                if (key > VK_9) selected = 0;
                if (selected) {
                    puts("\005SEL #");
                    putch('0' + selected);
                }
                putch('\207');
            } else if (key <= VK_UP) {
                if (!mask && selected) { // only in Bootloader mode
                    uint8_t isLoad = key == VK_DN;
                    Transfer(selected, isLoad);
                    // selected = 0;
                }
            } else if (key == VK_M) {
                if (mask) { // Install Bootloader only in user mode
                    for (uint32_t i = 0; i < 1024*4/256; i++) {
                        uint8_t buf[256] __attribute__((aligned(4)));
                        FLASH_Read(0x00000+256*i, buf, 256);
                        FLASH_Write(0x0F000+256*i, buf);
                        ShowProgress("\006", i, 1024*4/256);
                    }
                    puts("\004PLEASE REBOOT");
                }
            }
            while (KeyScan() != VK_NONE) delay(50);
        }
        UART_RX_Check();

        EVERY_MS(200, 
            static uint8_t show = 0;
            if (!mask && !handshaked && !selected) { // only in Bootloader mode
                if (!handshaked) {
                    static const char bootVersion[32] = {
                        0x01, 0x02, 0x04, 0x04, 0x18, 0x53, 0x57, 0x35,
                        0x4E, 0x47, 0xFF, 0x10, 0x0A, 0x00, 0x53, 0x00,
                        0x33, 0x2E, 0x30, 0x30, 0x2E, 0x30, 0x32, 0x00,
                        0x34, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20
                    };
                    memcpy(tx_content, bootVersion, sizeof(bootVersion));
                    UART_Reply(0x0518, sizeof(bootVersion));
                }
                show = !show;
            } else {
                show = 0;
            }
            puts(show ? "\007WAITING\204" : "\007\213");
        );

        // EVERY_MS(200, digitalToggle(LED_FLASH));
    }
}

