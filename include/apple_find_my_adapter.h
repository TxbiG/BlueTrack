#pragma once
#include <stdbool.h>
#include <stdint.h>

bool apple_find_my_adapter_init(void);
bool apple_find_my_adapter_start_advertising(const uint8_t adv_id[16], uint8_t battery_percent, bool separated);
bool apple_find_my_adapter_stop_advertising(void);
