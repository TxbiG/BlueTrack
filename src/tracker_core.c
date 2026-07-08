#include "tracker.h"
#include "platform_hal.h"
#include "motion_sensor.h"
#include "battery.h"
#include <string.h>

/* Single-instance pattern, consistent with the rest of this codebase's
 * embedded style (e.g. ble_adapter_stub.c's static connection state): there
 * is exactly one tracker per device, so a static pointer to it lets the BLE
 * transport layer (which only knows about commands, not tracker_core_t)
 * notify tracker_core of events without a circular include. */
static tracker_core_t *g_active_core = NULL;

bool tracker_core_init(tracker_core_t *core, tracker_network_mode_t mode) {
    if (!core) return false;
    memset(core, 0, sizeof(*core));

    if (!tracker_crypto_init(&core->crypto)) return false;
    owner_pairing_init(&core->pairing);
    anti_stalking_init(&core->anti_stalking, platform_get_unix_time());
    if (!motion_sensor_init()) return false;
    if (!battery_init()) return false;

    core->network = tracker_network_get_driver(mode);
    if (!core->network || !core->network->init) return false;

    g_active_core = core;
    return core->network->init();
}

void tracker_core_tick(tracker_core_t *core) {
    if (!core || !core->network) return;

    uint32_t now_s = platform_get_unix_time();

    /* Physical button press opens a pairing window. Requiring a physical
     * action (rather than allowing pairing on demand over BLE) stops a
     * nearby attacker from silently bonding to someone else's tracker. */
    if (platform_button_pressed_edge() && core->pairing.state == PAIRING_LOCKED) {
        owner_pairing_open_window(&core->pairing, now_s);
        platform_log("Pairing window opened via physical button press.");
    }

    core->crypto.epoch_counter = now_s / TRACKER_ID_ROTATION_SECONDS;
    tracker_crypto_generate_adv_id(&core->crypto, core->state.rotating_adv_id);

    owner_pairing_update(&core->pairing, now_s);
    core->state.owner_nearby = owner_pairing_is_owner_nearby();
    core->state.motion_detected = motion_sensor_detect_motion();
    core->state.battery_percent = battery_get_percent();
    if (core->state.battery_percent > 100u) core->state.battery_percent = 100u;

    anti_stalking_update(&core->anti_stalking,
                         core->state.owner_nearby,
                         core->state.motion_detected,
                         now_s);

    core->state.separated_from_owner = core->anti_stalking.separated_since_s != 0;

    if (core->network->rotate_identity) core->network->rotate_identity(now_s);
    if (core->network->start_advertising) {
        core->network->start_advertising(core->state.rotating_adv_id,
                                         core->state.battery_percent,
                                         core->state.separated_from_owner);
    }
}

void tracker_core_notify_factory_reset_command(void) {
    if (!g_active_core) return;
    owner_pairing_init(&g_active_core->pairing);
    tracker_crypto_reset(&g_active_core->crypto);
    platform_log("Tracker reset: pairing cleared and device secret rotated.");
}
