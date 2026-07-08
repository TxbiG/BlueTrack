#include "apple_find_my_adapter.h"
#include "platform_hal.h"

bool apple_find_my_adapter_init(void) {
    platform_log("Apple Find My adapter is a stub. Use Apple's official accessory program/specifications.");
    return false;
}

bool apple_find_my_adapter_start_advertising(const uint8_t adv_id[16], uint8_t battery_percent, bool separated) {
    (void)adv_id;
    (void)battery_percent;
    (void)separated;
    platform_log("Apple Find My advertising is not implemented in this open starter project.");
    return false;
}

bool apple_find_my_adapter_stop_advertising(void) {
    return true;
}
