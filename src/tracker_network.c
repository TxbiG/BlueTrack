#include "tracker.h"
#include "private_gatt.h"
#include "apple_find_my_adapter.h"
#include "google_find_hub_adapter.h"
#include "platform_hal.h"

static bool private_init(void);
static bool private_start(const uint8_t adv_id[16], uint8_t battery_percent, bool separated);
static bool private_stop(void);
static bool private_rotate(uint32_t now_s);
static bool private_ring(void);
static bool private_factory_reset(void);

static bool apple_init(void) { return apple_find_my_adapter_init(); }
static bool apple_start(const uint8_t id[16], uint8_t battery, bool sep) { return apple_find_my_adapter_start_advertising(id, battery, sep); }
static bool apple_stop(void) { return apple_find_my_adapter_stop_advertising(); }

static bool google_init(void) { return google_find_hub_adapter_init(); }
static bool google_start(const uint8_t id[16], uint8_t battery, bool sep) { return google_find_hub_adapter_start_advertising(id, battery, sep); }
static bool google_stop(void) { return google_find_hub_adapter_stop_advertising(); }

static const tracker_capabilities_t g_caps = {
    .supports_ios_private_app = true,
    .supports_android_private_app = true,
    .supports_apple_find_my = false,
    .supports_google_find_hub = false,
    .supports_secure_dfu = true,
    .supports_anti_stalking_alerts = true,
};

static const tracker_network_driver_t g_private_driver = {
    .init = private_init,
    .start_advertising = private_start,
    .stop_advertising = private_stop,
    .rotate_identity = private_rotate,
    .ring = private_ring,
    .factory_reset = private_factory_reset,
};

static const tracker_network_driver_t g_apple_driver = {
    .init = apple_init,
    .start_advertising = apple_start,
    .stop_advertising = apple_stop,
};

static const tracker_network_driver_t g_google_driver = {
    .init = google_init,
    .start_advertising = google_start,
    .stop_advertising = google_stop,
};

const tracker_capabilities_t *tracker_network_capabilities(void) {
    return &g_caps;
}

const tracker_network_driver_t *tracker_network_get_driver(tracker_network_mode_t mode) {
    switch (mode) {
        case TRACKER_MODE_PRIVATE_APP: return &g_private_driver;
        case TRACKER_MODE_APPLE_FIND_MY: return &g_apple_driver;
        case TRACKER_MODE_GOOGLE_FIND_HUB: return &g_google_driver;
        default: return &g_private_driver;
    }
}

static bool private_init(void) {
    return private_gatt_init();
}

extern bool private_ble_start_advertising(const uint8_t adv_id[16], uint8_t battery_percent, bool separated);
extern bool private_ble_stop_advertising(void);
extern bool private_ble_rotate_identity(uint32_t now_s);

static bool private_start(const uint8_t adv_id[16], uint8_t battery_percent, bool separated) {
    return private_ble_start_advertising(adv_id, battery_percent, separated);
}

static bool private_stop(void) {
    return private_ble_stop_advertising();
}

static bool private_rotate(uint32_t now_s) {
    return private_ble_rotate_identity(now_s);
}

static bool private_ring(void) {
    /* Previously this called platform_buzzer_ring_once() directly, skipping
     * the authentication check that private_gatt_handle_ring_command()
     * performs - meaning an unauthenticated/unencrypted link could have
     * triggered the buzzer. Routing through the access-checked handler
     * closes that gap. */
    return private_gatt_handle_ring_command();
}

static bool private_factory_reset(void) {
    return private_gatt_handle_factory_reset_command();
}
