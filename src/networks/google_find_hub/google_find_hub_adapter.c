#include "google_find_hub_adapter.h"
#include "platform_hal.h"

bool google_find_hub_adapter_init(void) {
    platform_log("Google Find Hub adapter is a stub. Implement official Fast Pair / Find Hub requirements.");
    return false;
}

bool google_find_hub_adapter_start_advertising(const uint8_t adv_id[16], uint8_t battery_percent, bool separated) {
    (void)adv_id;
    (void)battery_percent;
    (void)separated;
    platform_log("Google Find Hub advertising is not implemented in this open starter project.");
    return false;
}

bool google_find_hub_adapter_stop_advertising(void) {
    return true;
}
