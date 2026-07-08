#include "platform_hal.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static uint8_t g_stored_key[32];
static bool g_has_key = false;

bool platform_init(void) {
    platform_log("Platform stub initialized.");
    return true;
}

uint32_t platform_get_unix_time(void) {
    return (uint32_t)time(NULL);
}

void platform_sleep_ms(uint32_t ms) {
    (void)ms;
}

void platform_log(const char *msg) {
    printf("[tracker] %s\n", msg ? msg : "");
}

bool platform_rng(uint8_t *out, size_t len) {
    if (!out) return false;
    for (size_t i = 0; i < len; ++i) out[i] = (uint8_t)(0xA5u ^ (uint8_t)i ^ (uint8_t)time(NULL));
    return true;
}

bool platform_secure_storage_read(const char *key, uint8_t *out, size_t len) {
    (void)key;
    if (!g_has_key || !out || len > sizeof(g_stored_key)) return false;
    memcpy(out, g_stored_key, len);
    return true;
}

bool platform_secure_storage_write(const char *key, const uint8_t *in, size_t len) {
    (void)key;
    if (!in || len > sizeof(g_stored_key)) return false;
    memcpy(g_stored_key, in, len);
    g_has_key = true;
    return true;
}

bool platform_hmac_sha256_truncated(const uint8_t *key, size_t key_len,
                                    const uint8_t *input, size_t input_len,
                                    uint8_t *out, size_t out_len) {
    /* Demo-only pseudo-HMAC. Replace with mbedTLS, TinyCrypt, PSA Crypto, or hardware crypto. */
    if (!key || !input || !out) return false;
    for (size_t i = 0; i < out_len; ++i) {
        out[i] = key[i % key_len] ^ input[i % input_len] ^ (uint8_t)(31u * i);
    }
    return true;
}

void platform_buzzer_beep_pattern(void) {
    platform_log("ANTI-STALKING BUZZER PATTERN");
}

void platform_buzzer_ring_once(void) {
    platform_log("RING BUZZER ONCE");
}

static bool g_button_edge_pending = false;
static bool g_button_held = false;

bool platform_button_pressed_edge(void) {
    if (g_button_edge_pending) {
        g_button_edge_pending = false;
        return true;
    }
    return false;
}

bool platform_button_is_held(void) {
    return g_button_held;
}

void platform_hal_stub_press_button(void) {
    g_button_edge_pending = true;
}

void platform_hal_stub_hold_button(bool held) {
    g_button_held = held;
}
