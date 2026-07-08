#include "private_gatt.h"
#include "ble_adapter.h"
#include "platform_hal.h"
#include "tracker_core.h"

static void on_gatt_write(ble_gatt_write_id_t which) {
    switch (which) {
        case BLE_GATT_WRITE_RING:
            private_gatt_handle_ring_command();
            break;
        case BLE_GATT_WRITE_FACTORY_RESET:
            private_gatt_handle_factory_reset_command();
            break;
        default:
            break;
    }
}

bool private_gatt_init(void) {
    ble_security_config_t sec = {
        .lesc_required = true,
        .mitm_required = true,
        .bonding_required = true,
        .reject_legacy_pairing = true,
    };

    /* Previously nothing registered a GATT write callback at all, so a
     * phone-initiated Ring or Factory Reset command had no path from the
     * BLE stack into the application - it was defined all the way down to
     * the buzzer but never actually reachable. */
    ble_adapter_set_gatt_write_callback(on_gatt_write);

    return ble_adapter_init(&sec);
}

bool private_gatt_is_access_allowed(void) {
    return ble_adapter_get_security_level() == BLE_SECURITY_AUTHENTICATED_LESC;
}

bool private_gatt_handle_ring_command(void) {
    if (!private_gatt_is_access_allowed()) return false;
    platform_buzzer_ring_once();
    return true;
}

bool private_gatt_handle_factory_reset_command(void) {
    if (!private_gatt_is_access_allowed()) return false;

    /* Per docs/gatt_private_app.md, factory reset requires authenticated
     * LESC *and* physical confirmation. Without the physical-presence check,
     * anyone who had ever bonded to the tracker (e.g. a previous owner, or a
     * thief who briefly had it) could wipe it remotely at any time. */
    if (!platform_button_is_held()) {
        platform_log("Factory reset rejected: physical confirmation button not held.");
        return false;
    }

    tracker_core_notify_factory_reset_command();
    return true;
}
