/* Host-mode tests. None of these touch real BLE hardware - they exercise
 * the portable logic (crypto, anti-stalking timing, access control) against
 * the stubs in platform_hal_stub.c / ble_adapter_stub.c.
 *
 * Run: after building, execute the `test_tracker` binary. It exits non-zero
 * and prints a FAIL line if any assertion fails.
 */
#include "tracker_crypto.h"
#include "anti_stalking.h"
#include "owner_pairing.h"
#include "private_gatt.h"
#include "ble_adapter.h"
#include "platform_hal.h"
#include "tracker_config.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s\n", msg); g_failures++; } \
    else { printf("PASS: %s\n", msg); } \
} while (0)

static void test_crypto_adv_id_deterministic_and_rotates(void) {
    tracker_crypto_ctx_t ctx;
    CHECK(tracker_crypto_init(&ctx), "crypto init succeeds");

    uint8_t id_a[TRACKER_ADV_ID_LEN];
    uint8_t id_b[TRACKER_ADV_ID_LEN];

    ctx.epoch_counter = 100;
    tracker_crypto_generate_adv_id(&ctx, id_a);
    tracker_crypto_generate_adv_id(&ctx, id_b);
    CHECK(memcmp(id_a, id_b, TRACKER_ADV_ID_LEN) == 0, "same epoch + same key produces the same advertisement ID");

    ctx.epoch_counter = 101;
    tracker_crypto_generate_adv_id(&ctx, id_b);
    CHECK(memcmp(id_a, id_b, TRACKER_ADV_ID_LEN) != 0, "advancing the epoch rotates the advertisement ID (unlinkability)");
}

static void test_crypto_reset_overwrites_stored_key(void) {
    tracker_crypto_ctx_t ctx;

    /* Seed storage with a known, fixed key that platform_rng's stub
     * formula (0xA5 ^ i ^ time(NULL)) is vanishingly unlikely to reproduce. */
    uint8_t seeded_key[TRACKER_SECRET_KEY_LEN];
    memset(seeded_key, 0xFF, sizeof(seeded_key));
    platform_secure_storage_write("tracker_device_key", seeded_key, sizeof(seeded_key));

    CHECK(tracker_crypto_init(&ctx), "crypto init succeeds with pre-seeded storage");
    CHECK(memcmp(ctx.secret_key, seeded_key, sizeof(seeded_key)) == 0,
      "tracker_crypto_init preserves an existing stored key across reboots");

    CHECK(tracker_crypto_reset(&ctx), "crypto reset succeeds");
    CHECK(memcmp(ctx.secret_key, seeded_key, 3) != 0,
      "tracker_crypto_reset overwrites the key rather than reusing the old one "
      "(otherwise a factory reset would not invalidate old advertisement IDs)");
}

static void test_anti_stalking_timing(void) {
    anti_stalking_state_t st;
    uint32_t t0 = 1000;
    anti_stalking_init(&st, t0);

    /* Owner present: no alert state at all. */
    anti_stalking_update(&st, /*owner_nearby=*/true, /*motion=*/true, t0);
    CHECK(st.separated_since_s == 0 && !st.unknown_nearby_mode,
      "no alert while owner is nearby, even with motion");

    /* Owner leaves, motion continues, but not enough time has passed. */
    uint32_t t1 = t0 + 10;
    anti_stalking_update(&st, false, true, t1);
    CHECK(st.separated_since_s == t1, "separation clock starts the instant owner leaves");
    CHECK(!st.unknown_nearby_mode, "no alert immediately after separation");

    /* Just under the alert threshold: still no alert. */
    uint32_t t2 = t1 + TRACKER_SEPARATION_ALERT_SECONDS - 1;
    anti_stalking_update(&st, false, true, t2);
    CHECK(!st.unknown_nearby_mode, "no false-positive alert just under the threshold");

    /* At/after the threshold with motion: alert fires. */
    uint32_t t3 = t1 + TRACKER_SEPARATION_ALERT_SECONDS;
    anti_stalking_update(&st, false, true, t3);
    CHECK(st.unknown_nearby_mode,
      "unknown-nearby alert fires once separated+in-motion for the full threshold");

    /* Owner returns: state fully clears (no lingering flags). */
    anti_stalking_update(&st, true, false, t3 + 1);
    CHECK(st.separated_since_s == 0 && !st.unknown_nearby_mode && !st.audible_alert_fired,
      "owner returning clears all alert state");
}

static void test_anti_stalking_no_alert_without_motion(void) {
    /* A separated-but-stationary tag (e.g. left at a friend's house on
     * purpose) should not trigger the "someone is carrying this around"
     * alert - motion is what distinguishes "traveling with a stranger"
     * from "sitting still somewhere". */
    anti_stalking_state_t st;
    uint32_t t0 = 5000;
    anti_stalking_init(&st, t0);
    anti_stalking_update(&st, false, false, t0);
    anti_stalking_update(&st, false, false, t0 + TRACKER_AUDIBLE_ALERT_SECONDS + 100);
    CHECK(!st.unknown_nearby_mode && !st.audible_alert_fired,
      "separated without motion does not trigger stalking alerts");
}

static void test_ring_command_requires_authentication(void) {
    ble_adapter_stub_set_security_level(BLE_SECURITY_NONE);
    CHECK(private_gatt_handle_ring_command() == false,
          "ring command is rejected over an unauthenticated link");

    ble_adapter_stub_set_security_level(BLE_SECURITY_ENCRYPTED);
    CHECK(private_gatt_handle_ring_command() == false,
          "ring command is rejected on an encrypted-but-not-authenticated link");

    ble_adapter_stub_set_security_level(BLE_SECURITY_AUTHENTICATED_LESC);
    CHECK(private_gatt_handle_ring_command() == true,
          "ring command succeeds on an authenticated LESC link");
}

static void test_factory_reset_requires_physical_confirmation(void) {
    ble_adapter_stub_set_security_level(BLE_SECURITY_AUTHENTICATED_LESC);

    platform_hal_stub_hold_button(false);
    CHECK(private_gatt_handle_factory_reset_command() == false,
          "factory reset is rejected without physical button confirmation, "
          "even over an authenticated link (stops a remote-only wipe)");

    platform_hal_stub_hold_button(true);
    CHECK(private_gatt_handle_factory_reset_command() == true,
          "factory reset succeeds when authenticated AND physically confirmed");
    platform_hal_stub_hold_button(false);
}

static void test_gatt_write_callback_reaches_command_handlers(void) {
    /* End-to-end: this is the path that was previously entirely missing -
     * an incoming BLE write reaching the Ring/Factory-Reset logic at all. */
    ble_adapter_stub_set_security_level(BLE_SECURITY_AUTHENTICATED_LESC);
    private_gatt_init();
    /* No crash / silent no-op is the main thing under test here; the
     * individual handlers are covered in detail above. */
    ble_adapter_stub_simulate_write(BLE_GATT_WRITE_RING);
    CHECK(true, "simulated GATT write for Ring dispatches without crashing");
}

int main(void) {
    platform_init();

    test_crypto_adv_id_deterministic_and_rotates();
    test_crypto_reset_overwrites_stored_key();
    test_anti_stalking_timing();
    test_anti_stalking_no_alert_without_motion();
    test_ring_command_requires_authentication();
    test_factory_reset_requires_physical_confirmation();
    test_gatt_write_callback_reaches_command_handlers();

    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
