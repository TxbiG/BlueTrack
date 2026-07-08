#include "ble_adapter.h"
#include "platform_hal.h"
#include <stdio.h>

static ble_security_level_t g_security = BLE_SECURITY_AUTHENTICATED_LESC;
static bool g_owner_connected = true;

bool ble_adapter_init(const ble_security_config_t *security) {
    if (!security) return false;
    if (!security->lesc_required || !security->mitm_required || !security->bonding_required || !security->reject_legacy_pairing) {
        return false;
    }
    platform_log("BLE adapter stub initialized with LESC + MITM + bonding.");
    return true;
}

bool ble_adapter_set_private_resolvable_address(void) {
    platform_log("BLE private resolvable address rotation hook.");
    return true;
}

bool ble_adapter_start_advertising(const uint8_t *payload, size_t payload_len) {
    (void)payload;
    char msg[96];
    snprintf(msg, sizeof(msg), "Advertising private tracker payload length=%u", (unsigned)payload_len);
    platform_log(msg);
    return true;
}

bool ble_adapter_stop_advertising(void) {
    platform_log("Advertising stopped.");
    return true;
}

bool ble_adapter_is_owner_connected(void) {
    return g_owner_connected;
}

ble_security_level_t ble_adapter_get_security_level(void) {
    return g_security;
}

bool ble_adapter_send_notification(uint16_t characteristic_id, const uint8_t *data, size_t len) {
    (void)characteristic_id;
    (void)data;
    (void)len;
    return g_security == BLE_SECURITY_AUTHENTICATED_LESC;
}

static ble_gatt_write_cb_t g_write_cb = NULL;

void ble_adapter_set_gatt_write_callback(ble_gatt_write_cb_t cb) {
    g_write_cb = cb;
}

void ble_adapter_stub_simulate_write(ble_gatt_write_id_t which) {
    if (g_write_cb) g_write_cb(which);
}

void ble_adapter_stub_set_security_level(ble_security_level_t level) {
    g_security = level;
}

void ble_adapter_stub_set_owner_connected(bool connected) {
    g_owner_connected = connected;
}
