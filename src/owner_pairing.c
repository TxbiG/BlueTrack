#include "tracker.h"
#include "ble_adapter.h"
#include <string.h>

void owner_pairing_init(owner_pairing_t *pairing) {
    if (!pairing) return;
    memset(pairing, 0, sizeof(*pairing));
    pairing->state = PAIRING_LOCKED;
}

void owner_pairing_open_window(owner_pairing_t *pairing, uint32_t now_s) {
    if (!pairing) return;
    pairing->state = PAIRING_WINDOW_OPEN;
    pairing->pairing_window_expires_s = now_s + TRACKER_PAIRING_WINDOW_SECONDS;
}

void owner_pairing_update(owner_pairing_t *pairing, uint32_t now_s) {
    if (!pairing) return;
    if (pairing->state == PAIRING_WINDOW_OPEN && now_s >= pairing->pairing_window_expires_s) {
        pairing->state = PAIRING_LOCKED;
    }
    if (owner_pairing_is_secure_owner_session()) {
        pairing->state = PAIRING_COMPLETE;
        pairing->bonded_to_owner = true;
    }
}

bool owner_pairing_is_owner_nearby(void) {
    return ble_adapter_is_owner_connected() && owner_pairing_is_secure_owner_session();
}

bool owner_pairing_is_secure_owner_session(void) {
#if TRACKER_REQUIRE_SECURE_OWNER
    return ble_adapter_get_security_level() == BLE_SECURITY_AUTHENTICATED_LESC;
#else
    return ble_adapter_get_security_level() >= BLE_SECURITY_ENCRYPTED;
#endif
}
