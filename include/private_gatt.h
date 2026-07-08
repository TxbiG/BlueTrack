#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    TRACKER_CHAR_BATTERY = 1,
    TRACKER_CHAR_RING = 2,
    TRACKER_CHAR_STATUS = 3,
    TRACKER_CHAR_FACTORY_RESET = 4
} tracker_characteristic_id_t;

bool private_gatt_init(void);
bool private_gatt_handle_ring_command(void);
bool private_gatt_handle_factory_reset_command(void);
bool private_gatt_is_access_allowed(void);
