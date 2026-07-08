#include "ble_adapter.h"
#include "tracker_config.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

bool private_ble_start_advertising(const uint8_t adv_id[16], uint8_t battery_percent, bool separated) {
    uint8_t payload[24];
    memset(payload, 0, sizeof(payload));

    payload[0] = TRACKER_PROTOCOL_VERSION;
    payload[1] = separated ? 1u : 0u;
    payload[2] = battery_percent / 10u; /* privacy-preserving battery bucket */
    memcpy(&payload[3], adv_id, 16);

    return ble_adapter_start_advertising(payload, sizeof(payload));
}

bool private_ble_stop_advertising(void) {
    return ble_adapter_stop_advertising();
}

bool private_ble_rotate_identity(uint32_t now_s) {
    (void)now_s;
    return ble_adapter_set_private_resolvable_address();
}
