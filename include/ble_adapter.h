#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    BLE_SECURITY_NONE = 0,
    BLE_SECURITY_ENCRYPTED,
    BLE_SECURITY_AUTHENTICATED_LESC
} ble_security_level_t;

typedef struct {
    bool lesc_required;
    bool mitm_required;
    bool bonding_required;
    bool reject_legacy_pairing;
} ble_security_config_t;

bool ble_adapter_init(const ble_security_config_t *security);
bool ble_adapter_set_private_resolvable_address(void);
bool ble_adapter_start_advertising(const uint8_t *payload, size_t payload_len);
bool ble_adapter_stop_advertising(void);
bool ble_adapter_is_owner_connected(void);
ble_security_level_t ble_adapter_get_security_level(void);
bool ble_adapter_send_notification(uint16_t characteristic_id, const uint8_t *data, size_t len);

/* Incoming GATT writes from the owner's phone app (Ring, Factory Reset).
 * On real hardware the vendor BLE stack's GATT write event handler should
 * call whatever callback was registered here. This was previously entirely
 * missing: the firmware could send notifications but had no path for a
 * phone-initiated command (e.g. "make my tracker beep") to ever reach the
 * application layer. */
typedef enum {
    BLE_GATT_WRITE_RING = 1,
    BLE_GATT_WRITE_FACTORY_RESET = 2,
} ble_gatt_write_id_t;

typedef void (*ble_gatt_write_cb_t)(ble_gatt_write_id_t which);

void ble_adapter_set_gatt_write_callback(ble_gatt_write_cb_t cb);

/* STUB/DEMO-ONLY: simulates the phone app performing an authenticated GATT
 * write. A real vendor BLE stack invokes the registered callback directly
 * from its own event handler; this exists purely so host builds and tests
 * can exercise the command path without real BLE hardware. Do not call this
 * from production firmware code. */
void ble_adapter_stub_simulate_write(ble_gatt_write_id_t which);

/* STUB/DEMO-ONLY: this file hardcodes an always-connected, always-fully-
 * authenticated link, which means access-control denial paths (e.g. "reject
 * a Ring command over an unauthenticated link") and the anti-stalking
 * "separated from owner" path could never actually be exercised or tested.
 * These setters exist only so host builds/tests can simulate both states. */
void ble_adapter_stub_set_security_level(ble_security_level_t level);
void ble_adapter_stub_set_owner_connected(bool connected);
