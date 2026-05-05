#include "apis.h"
#include "bk4819.h"
#include "printf.h"
// By x7890


#define MENU_AT(id) (menu_sel == id ? (menu_isediting ? '\t' : '\v') : '\200')
#define MENU_CONSTRAIN(menu_var, min, max) do { \
        if (key == VK_UP && ++menu_var > max) menu_var = min; \
        if (key == VK_DN && --menu_var < min) menu_var = max; \
    } while (0)

int8_t menu_sel = 0;
uint8_t menu_isediting = 0;

int freq_center = 438000000;
int bw_span = 2, scan_cnt = 120;
int mod_isFM = 1;
int PGA_Gain = 7, Mixer_Gain = 3, LNA_Gain1 = 0, LNA_Gain2 = 0;
int rssi_thre = -90;

static const int8_t PGA_Gains[8] = {-33, -27, -21, -15, -9, -6, -3, 0};
static const int8_t Mixer_Gains[4] = {-8, -6, -3, 0};
static const int8_t LNA_Gain1s[8] = {-24, -19, -13, -9, -6, -4, -2, 0};
static const int8_t LNA_Gain2s[4] = {-19, -16, -11, 0};



void App_Help(void) {
    int n = 0;
    puts("\f\v\206RF Scanner HELP\206\v");
    LCD_Goto(++n, 0); puts("^/v   Up/Down");
    LCD_Goto(++n, 0); puts("M     Enter/Exit Menu");
    // LCD_Goto(++n, 0); puts("*     Pause/Resume");
    LCD_Goto(++n, 0); puts("SIDE1 Toggle Speaker");
    LCD_Goto(++n, 0); puts("SIDE2 Toggle BackLight");
    LCD_Goto(++n, 0); puts("EXIT  Return");
    while (KeyScan() != VK_NONE) delay(10);
    while (KeyScan() == VK_NONE);
    puts("\f\v\210RF Scanner\210\v");
}

int main(void) {
    BK4819_Init();
    Speaker_Enable();
    BK4819_SetRF(RX_ON | UHF_ON);
    puts("\f\v\210RF Scanner\210\v");

    // BK4819_SetAfGain((BK4819_AF_Gain_TypeDef){ .Reserved = 3, .AF_Gain1 = 0, .AF_Gain2 = 63, .DAC_Gain = 15 });
    BK4819_SetAgc(3, (BK4819_AGC_TypeDef){ .PGA_Gain = PGA_Gain, .Mixer_Gain = Mixer_Gain, .LNA_Gain1 = LNA_Gain1, .LNA_Gain2 = LNA_Gain2 });
    BK4819_SetAgcFixIndex(3);

    BK4819_SetBwMode(bw_span);
    BK4819_SetFreq(freq_center);

    uint8_t isRunning = 1;
    int pos = 0;
    int pos_display = -65;
    int rssi_display = 0;

    uint8_t digits[16] = {};
    uint8_t num_digits = 0;

    for (;;) {
        uint8_t key = KeyScan();
        switch (key) {
            // case VK_UP: freq_center += 100000; BK4819_SetFreq(freq_center); break;
            // case VK_DN: freq_center -= 100000; BK4819_SetFreq(freq_center); break;
            case VK_UP:
            case VK_DN:
                if (menu_isediting) {
                    switch (menu_sel) {
                        case 0: 
                            if (key == VK_UP) freq_center += 500000;
                            if (key == VK_DN) freq_center -= 500000;
                            BK4819_SetFreq(freq_center);
                            break;
                        case 1:
                            MENU_CONSTRAIN(bw_span, 0, 2);
                            BK4819_SetBwMode(bw_span);
                            break;
                            case 2:
                            if (key == VK_UP && scan_cnt < 120) scan_cnt *= 2;
                            if (key == VK_DN && scan_cnt > 15) scan_cnt /= 2;
                            putch('\f');
                            pos = 0;
                            break;
                        case 3:
                            MENU_CONSTRAIN(mod_isFM, 0, 1);
                            BK4819_SetAfOutput(mod_isFM ? AF_FM : AF_AM);
                            break;
                        case 4: MENU_CONSTRAIN(PGA_Gain, 0, 7); break;
                        case 5: MENU_CONSTRAIN(Mixer_Gain, 0, 4); break;
                        case 6: MENU_CONSTRAIN(LNA_Gain1, 0, 7); break;
                        case 7: MENU_CONSTRAIN(LNA_Gain2, 0, 4); break;
                        case 8:
                            if (key == VK_UP) { rssi_thre += 5; }
                            if (key == VK_DN) { rssi_thre -= 5; }
                            break;
                    }
                    if (menu_sel >= 4 && menu_sel < 4+4) {
                        BK4819_SetAgc(3, (BK4819_AGC_TypeDef){ .PGA_Gain = PGA_Gain, .Mixer_Gain = Mixer_Gain, .LNA_Gain1 = LNA_Gain1, .LNA_Gain2 = LNA_Gain2 });
                    }
                } else {
                    num_digits = 0;
                    MENU_CONSTRAIN(menu_sel, 0, 8);
                }
                break;
            case VK_M:
                menu_isediting = !menu_isediting;
                if (menu_isediting == 0 && menu_sel == 0 && num_digits > 0) {
                    freq_center = (((((digits[0] * 10 + digits[1]) * 10 + digits[2]) * 10 + digits[3]) * 10 + digits[4]) * 10 + digits[5]) * 1000;
                    BK4819_SetFreq(freq_center);
                }
                num_digits = 0;
                break;
            case VK_STAR:
                // isRunning = !isRunning;
                break;

            case VK_0:
            case VK_1:
            case VK_2:
            case VK_3:
            case VK_4:
            case VK_5:
            case VK_6:
            case VK_7:
            case VK_8:
            case VK_9:
                if (num_digits < sizeof(digits)) {
                    digits[num_digits++] = key;
                    LCD_Goto(0, num_digits*5);
                    printf("\v%d\v", key);
                }
                break;

            case VK_SIDE1: Speaker_Toggle(); break;
            case VK_SIDE2: Backlight_Toggle(); break;
            case VK_F: App_Help(); break;
            case VK_EXIT: goto exit;
        }
        while (KeyScan() != VK_NONE) ;


        EVERY_MS(100,
            // LCD_Goto(2, 0); printf("%.6d MHz  %d dBm", freq, BK4819_GetRssi() / 2 - 160);
            // printf("\010\v\203RF Scanner: %s\203\v", isRunning ? "Running" : "Paused ");
            if (num_digits == 0) printf("\010\v\210RF Scanner\210\v");
            printf("\007%6.3d  %c%6.3d%c  %6.3d",
                freq_center / 1000 - ((25*scan_cnt/2) >> ((bw_span+1)%3)),
                MENU_AT(0), freq_center / 1000, MENU_AT(0),
                freq_center / 1000 + ((25*scan_cnt/2) >> ((bw_span+1)%3))
            );
            printf("\001Span %c%.2d%c*%c%d%c=%.2dMHz %c%s%c\206",
                MENU_AT(1), 2500 >> ((bw_span+1)%3), MENU_AT(1),
                MENU_AT(2), scan_cnt, MENU_AT(2), (2500 >> ((bw_span+1)%3)) * scan_cnt / 1000,
                MENU_AT(3), mod_isFM ? "FM" : "AM", MENU_AT(3)
            );
            printf("\002Gain %c%d%c%c%+d%c%c%+d%c%c%+d%c = %d dB\206",
                MENU_AT(4), PGA_Gains[PGA_Gain], MENU_AT(4),
                MENU_AT(5), Mixer_Gains[Mixer_Gain], MENU_AT(5),
                MENU_AT(6), LNA_Gain1s[LNA_Gain1], MENU_AT(6),
                MENU_AT(7), LNA_Gain2s[LNA_Gain2], MENU_AT(7),
                PGA_Gains[PGA_Gain]+Mixer_Gains[Mixer_Gain]+LNA_Gain1s[LNA_Gain1]+LNA_Gain2s[LNA_Gain2]
            );
            printf("\003Cur %6.3d %d dBm @%c%d%c\206",
                (pos_display == -65 ? 0 : (freq_center + ((25000 * pos_display) >> ((bw_span+1)%3)))) / 1000,
                rssi_display,
                MENU_AT(8), rssi_thre, MENU_AT(8)
            );

            LCD_Goto(6, 2);
            for (int i = -120/2-1; i <= 120/2+1; i++) {
                int freq = freq_center / 1000 + ((25*i) >> ((bw_span+1)%3));
                uint8_t cur = 0;
                if (i >= -scan_cnt/2 && i <= scan_cnt/2) cur |= (1U << 1);
                if (i >= -scan_cnt/2 && i <= scan_cnt/2 && freq % 100 == 0) cur |= (1U << 2);
                if (i >= -scan_cnt/2 && i <= scan_cnt/2 && freq % 500 == 0) cur |= (1U << 3);
                if (i >= -scan_cnt/2 && i <= scan_cnt/2 && freq % 1000 == 0) cur |= (1U << 4);
                if (i >= -scan_cnt/2 && i <= scan_cnt/2 && pos_display == i) cur |= (1U << 6);
                if (i >= -scan_cnt/2-1 && i <= scan_cnt/2+1 && i >= pos_display-1 && i <= pos_display+1) cur |= (1U << 7);
                LCD_WaitCanSend();
                LCD_Send(cur);
            }
        );

        // EVERY_MS(1, 
            int rssi = BK4819_GetRssi() / 2 - 160;
            int bar = (rssi + 140) / 5; // -140 + [0, 80] dBm
            if (bar > 16) bar = 16;
            if (bar < 0) bar = 0;
            uint8_t cur = 0;
            for (int i = 0; i < 8; i++) {
                if (bar >= 8 + i) cur |= (1U << (7 - i));
            }
            LCD_Goto(4, 2 + (pos + 61));
            LCD_Send(cur);
            cur = 0;
            for (int i = 0; i < 8; i++) {
                if (bar >= i) cur |= (1U << (7 - i));
            }
            LCD_Goto(5, 2 + (pos + 61));
            LCD_Send(cur);

            if (isRunning && rssi >= rssi_thre) {
                Speaker_Enable();
                rssi_display = rssi;
                pos_display = pos;
            } else {
                Speaker_Disable();
                if (++pos > scan_cnt/2) {
                    pos = -scan_cnt/2;
                }
                rssi_display = rssi;
                pos_display = -65;
                BK4819_SetFreq(freq_center + ((25000 * pos) >> ((bw_span+1)%3)));
            }

        // );
    }

exit:
    BK4819_SetRF(RF_DISABLE);
    BK4819_DeInit();
    Speaker_Disable();
    while (KeyScan() != VK_NONE) delay(10);
    return 0;
}
