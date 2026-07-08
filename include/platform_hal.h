#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

bool platform_init(void);
uint32_t platform_get_unix_time(void);
void platform_sleep_ms(uint32_t ms);
void platform_log(const char *msg);

bool platform_rng(uint8_t *out, size_t len);
bool platform_secure_storage_read(const char *key, uint8_t *out, size_t len);
bool platform_secure_storage_write(const char *key, const uint8_t *in, size_t len);

bool platform_hmac_sha256_truncated(const uint8_t *key, size_t key_len,
                                    const uint8_t *input, size_t input_len,
                                    uint8_t *out, size_t out_len);

void platform_buzzer_beep_pattern(void);
void platform_buzzer_ring_once(void);

/* Physical button, required per the security model for (a) opening a
 * pairing window and (b) confirming a factory reset in person - so a
 * stolen/compromised phone bonded to the tracker can't wipe it remotely
 * with no physical access. */
bool platform_button_pressed_edge(void); /* true once per press, then clears */
bool platform_button_is_held(void);      /* true while physically held down */

/* STUB/DEMO-ONLY test hooks. Only meaningful against platform_hal_stub.c's
 * host build; a real platform_hal implementation would drive these from a
 * GPIO interrupt instead of exposing setters. */
void platform_hal_stub_press_button(void);
void platform_hal_stub_hold_button(bool held);
