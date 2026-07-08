#include "battery.h"

bool battery_init(void) {
    return true;
}

uint8_t battery_get_percent(void) {
    /* Replace with ADC measurement and discharge curve. */
    return 90;
}
