#pragma once
#include <stdint.h>
#include <stdbool.h>

#define TRACKER_ADV_ID_LEN             16u
#define TRACKER_SECRET_KEY_LEN         32u
#define TRACKER_ID_ROTATION_SECONDS    900u
#define TRACKER_PAIRING_WINDOW_SECONDS 120u

#define TRACKER_SEPARATION_ALERT_SECONDS      (8u * 60u * 60u)
#define TRACKER_AUDIBLE_ALERT_SECONDS         (24u * 60u * 60u)

#define TRACKER_PROTOCOL_VERSION       1u
#define TRACKER_ENABLE_ANTI_STALKING   1
#define TRACKER_REQUIRE_SECURE_OWNER   1
#define TRACKER_ENABLE_SIGNED_DFU      1

typedef enum {
    PAIRING_LOCKED = 0,
    PAIRING_WINDOW_OPEN,
    PAIRING_COMPLETE
} pairing_state_t;

typedef enum {
    TRACKER_MODE_PRIVATE_APP = 0,
    TRACKER_MODE_APPLE_FIND_MY,
    TRACKER_MODE_GOOGLE_FIND_HUB
} tracker_network_mode_t;


typedef struct {
    pairing_state_t state;
    uint32_t pairing_window_expires_s;
    bool bonded_to_owner;
} owner_pairing_t;

typedef struct {
    uint32_t separated_since_s;
    uint32_t last_owner_seen_s;
    bool unknown_nearby_mode;
    bool audible_alert_fired;
} anti_stalking_state_t;

typedef struct {
    uint8_t secret_key[TRACKER_SECRET_KEY_LEN];
    uint32_t epoch_counter;
} tracker_crypto_ctx_t;

typedef struct {
    bool supports_ios_private_app;
    bool supports_android_private_app;
    bool supports_apple_find_my;
    bool supports_google_find_hub;
    bool supports_secure_dfu;
    bool supports_anti_stalking_alerts;
} tracker_capabilities_t;

typedef struct {
    bool (*init)(void);
    bool (*start_advertising)(const uint8_t adv_id[16], uint8_t battery_percent, bool separated);
    bool (*stop_advertising)(void);
    bool (*rotate_identity)(uint32_t now_s);
    bool (*ring)(void);
    bool (*factory_reset)(void);
} tracker_network_driver_t;

typedef struct {
    uint8_t rotating_adv_id[TRACKER_ADV_ID_LEN];
    bool motion_detected;
    bool owner_nearby;
    bool separated_from_owner;
    uint8_t battery_percent;
} tracker_state_t;

typedef struct {
    tracker_crypto_ctx_t crypto;
    anti_stalking_state_t anti_stalking;
    owner_pairing_t pairing;
    tracker_state_t state;
    const tracker_network_driver_t *network;
} tracker_core_t;

const tracker_capabilities_t *tracker_network_capabilities(void);
const tracker_network_driver_t *tracker_network_get_driver(tracker_network_mode_t mode);


void owner_pairing_init(owner_pairing_t *pairing);
void owner_pairing_open_window(owner_pairing_t *pairing, uint32_t now_s);
void owner_pairing_update(owner_pairing_t *pairing, uint32_t now_s);
bool owner_pairing_is_owner_nearby(void);
bool owner_pairing_is_secure_owner_session(void);
void anti_stalking_init(anti_stalking_state_t *state, uint32_t now_s);
void anti_stalking_update(anti_stalking_state_t *state, bool owner_nearby, bool motion_detected, uint32_t now_s);

bool tracker_crypto_init(tracker_crypto_ctx_t *ctx);
bool tracker_crypto_generate_adv_id(tracker_crypto_ctx_t *ctx, uint8_t out_adv_id[TRACKER_ADV_ID_LEN]);

/* Forces generation of a brand-new device secret and overwrites secure
 * storage, regardless of what key (if any) was already stored. Use for
 * factory reset: tracker_crypto_init() intentionally preserves an existing
 * key across reboots, which is correct for normal operation but wrong for
 * a reset - a reset must invalidate old advertisement IDs so a previous
 * owner (or anyone who observed them) can't correlate the reset device. */
bool tracker_crypto_reset(tracker_crypto_ctx_t *ctx);


bool tracker_core_init(tracker_core_t *core, tracker_network_mode_t mode);
void tracker_core_tick(tracker_core_t *core);

/* Called by the network layer (see private_gatt.c) once it has verified an
 * incoming factory-reset command is authenticated AND physically confirmed.
 * tracker_core owns the pairing/crypto state, so it - not the transport
 * layer - performs the actual reset. */
void tracker_core_notify_factory_reset_command(void);


