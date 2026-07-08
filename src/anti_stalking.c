#include "tracker.h"
#include "platform_hal.h"
#include <string.h>

void anti_stalking_init(anti_stalking_state_t *state, uint32_t now_s) {
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->last_owner_seen_s = now_s;
}

void anti_stalking_update(anti_stalking_state_t *state, bool owner_nearby, bool motion_detected, uint32_t now_s) {
    if (!state) return;

#if TRACKER_ENABLE_ANTI_STALKING
    if (owner_nearby) {
        state->last_owner_seen_s = now_s;
        state->separated_since_s = 0;
        state->unknown_nearby_mode = false;
        state->audible_alert_fired = false;
        return;
    }

    if (state->separated_since_s == 0) {
        state->separated_since_s = now_s;
    }

    uint32_t separated_duration = now_s - state->separated_since_s;

    if (motion_detected && separated_duration >= TRACKER_SEPARATION_ALERT_SECONDS) {
        state->unknown_nearby_mode = true;
    }

    if (motion_detected && separated_duration >= TRACKER_AUDIBLE_ALERT_SECONDS && !state->audible_alert_fired) {
        platform_buzzer_beep_pattern();
        state->audible_alert_fired = true;
    }
#else
    (void)owner_nearby;
    (void)motion_detected;
    (void)now_s;
#endif
}
