#include "apis.h"
// By x7890

int main() {
    for (int i = 0; i < 10; i++) {
        Backlight_Toggle();
        delay(500);
    }
    for (int i = 0; i < 10; i++) {
        digitalWrite(LED_FLASH, !(i % 2));
        delay(500);
    }
    return 0;
}
