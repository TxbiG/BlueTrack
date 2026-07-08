#include "tracker.h"
#include "platform_hal.h"
#include <string.h>

bool tracker_crypto_init(tracker_crypto_ctx_t *ctx) {
    if (!ctx) return false;
    memset(ctx, 0, sizeof(*ctx));

    if (!platform_secure_storage_read("tracker_device_key", ctx->secret_key, TRACKER_SECRET_KEY_LEN)) {
        if (!platform_rng(ctx->secret_key, TRACKER_SECRET_KEY_LEN)) return false;
        if (!platform_secure_storage_write("tracker_device_key", ctx->secret_key, TRACKER_SECRET_KEY_LEN)) return false;
    }

    ctx->epoch_counter = platform_get_unix_time() / TRACKER_ID_ROTATION_SECONDS;
    return true;
}

bool tracker_crypto_reset(tracker_crypto_ctx_t *ctx) {
    if (!ctx) return false;
    if (!platform_rng(ctx->secret_key, TRACKER_SECRET_KEY_LEN)) return false;
    if (!platform_secure_storage_write("tracker_device_key", ctx->secret_key, TRACKER_SECRET_KEY_LEN)) return false;
    ctx->epoch_counter = platform_get_unix_time() / TRACKER_ID_ROTATION_SECONDS;
    return true;
}

bool tracker_crypto_generate_adv_id(tracker_crypto_ctx_t *ctx, uint8_t out_adv_id[TRACKER_ADV_ID_LEN]) {
    if (!ctx || !out_adv_id) return false;

    uint8_t input[8];
    input[0] = 'T';
    input[1] = 'R';
    input[2] = 'K';
    input[3] = '1';
    input[4] = (uint8_t)(ctx->epoch_counter >> 24);
    input[5] = (uint8_t)(ctx->epoch_counter >> 16);
    input[6] = (uint8_t)(ctx->epoch_counter >> 8);
    input[7] = (uint8_t)(ctx->epoch_counter);

    return platform_hmac_sha256_truncated(ctx->secret_key, TRACKER_SECRET_KEY_LEN,
                                          input, sizeof(input),
                                          out_adv_id, TRACKER_ADV_ID_LEN);
}
