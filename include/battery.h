#pragma once
#include <stdint.h>
#include <stdbool.h>

bool battery_init(void);
uint8_t battery_get_percent(void);
