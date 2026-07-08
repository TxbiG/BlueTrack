#include "tracker.h"
#include "platform_hal.h"
#include "ble_adapter.h"

int main(void) {
    platform_init();

    tracker_core_t tracker;
    if (!tracker_core_init(&tracker, TRACKER_MODE_PRIVATE_APP)) {
        platform_log("Tracker init failed.");
        return 1;
    }

    tracker_core_tick(&tracker);

    /* Demonstrate the Ring command path: phone app writes to the Ring
     * characteristic -> ble_adapter's write callback -> access-checked
     * handler -> buzzer. */
    platform_log("--- Simulating phone app: Ring my tracker ---");
    ble_adapter_stub_simulate_write(BLE_GATT_WRITE_RING);

    /* Demonstrate that factory reset is refused without physical
     * confirmation, then succeeds once the button is held. */
    platform_log("--- Simulating phone app: Factory reset (button NOT held) ---");
    ble_adapter_stub_simulate_write(BLE_GATT_WRITE_FACTORY_RESET);

    platform_log("--- Simulating phone app: Factory reset (button held) ---");
    platform_hal_stub_hold_button(true);
    ble_adapter_stub_simulate_write(BLE_GATT_WRITE_FACTORY_RESET);
    platform_hal_stub_hold_button(false);

    tracker_core_tick(&tracker);
    tracker_core_tick(&tracker);

    platform_log("Demo complete. On real hardware, run tracker_core_tick() forever or from an RTOS task.");
    return 0;
}
