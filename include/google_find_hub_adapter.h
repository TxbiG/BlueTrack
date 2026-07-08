#pragma once
#include <stdbool.h>
#include <stdint.h>

bool google_find_hub_adapter_init(void);
bool google_find_hub_adapter_start_advertising(const uint8_t adv_id[16], uint8_t battery_percent, bool separated);
bool google_find_hub_adapter_stop_advertising(void);
