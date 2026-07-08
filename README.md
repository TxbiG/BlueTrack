# Bluetooth tag

A low-level embedded-C starter project for a secure item tracker for your own belongings.

This project is **not** an AirTag clone and does not implement private Apple Find My protocols. It provides a safe private BLE tracker architecture with:

- BLE advertising adapter layer
- Secure owner pairing model
- Rotating anonymous advertisement IDs
- Rotating BLE private-address hooks
- Anti-stalking separation/motion alert logic
- Battery and motion sensor abstractions
- Signed firmware-update placeholder
- Apple Find My and Google Find Hub adapter stubs for official-program integration

## Supported modes

| Mode | Status | Notes |
|---|---:|---|
| Private BLE app mode | Starter implementation | Works with your own iOS/Android app |
| Apple Find My | Stub only | Requires Apple's official accessory program/specs |
| Google Find Hub | Stub only | Requires Google's Find Hub / Fast Pair requirements |

## Safety and privacy principles

The tracker should never broadcast a fixed identity. The firmware rotates anonymous advertising IDs and should use BLE private resolvable addresses on real hardware. Anti-stalking logic should be enabled in production and the buzzer should not be removable without disabling the product.

## Build

This is portable C. It includes a host demo build using CMake:

```bash
cmake -S . -B build
cmake --build build
./build/secure_tracker_demo
ctest --test-dir build     # runs host-mode unit tests
```

If you don't have CMake, you can also build directly:
```bash
gcc -std=c11 -Wall -Wextra -Iinclude -o secure_tracker_demo \
  src/main.c src/tracker_core.c src/tracker_crypto.c src/anti_stalking.c src/owner_pairing.c \
  src/motion_sensor.c src/battery.c src/platform_hal_stub.c src/ble_adapter_stub.c src/tracker_network.c \
  src/networks/private_app/private_ble.c src/networks/private_app/private_gatt.c \
  src/networks/apple_find_my/apple_find_my_adapter.c src/networks/google_find_hub/google_find_hub_adapter.c
```

For real firmware, replace `src/platform_hal_stub.c` and `src/ble_adapter_stub.c` with your BLE SoC SDK implementations.

## What was fixed in this pass

**Real bugs:**
- `CMakeLists.txt` was missing `src/networks/private_app/private_gatt.c` from the build - the project failed to link at all (`undefined reference to private_gatt_init`).
- The BLE transport had **no path for an incoming phone-app command to ever reach the firmware**: `ble_adapter.h` had no GATT-write callback mechanism, so `private_gatt_handle_ring_command()` and the `ring`/`factory_reset` entries in `tracker_network_driver_t` were fully implemented but unreachable dead code. Added `ble_adapter_set_gatt_write_callback()` and wired `private_gatt_init()` to register it, so a phone writing to the Ring or Factory Reset characteristic now actually does something.
- `private_ring()` in `tracker_network.c` called the buzzer directly, **bypassing** the authentication check that `private_gatt_handle_ring_command()` already implemented elsewhere - meaning an unauthenticated link could have triggered the buzzer. Now routed through the access-checked handler.
- Factory reset was a `platform_log()` no-op. It's now real: requires an authenticated LESC link **and** a physically-held confirmation button (per this README's own production checklist, which listed that requirement but nothing implemented it), then clears the owner-pairing bond and rotates the device secret via a new `tracker_crypto_reset()` - `tracker_crypto_init()` intentionally *preserves* an existing key across reboots, so calling it again on reset would have silently kept the old key and old advertisement-ID history correlatable.
- `owner_pairing_open_window()` existed but was never called from anywhere - there was no way to actually initiate pairing on a real device. Wired to a physical button-press edge in `tracker_core_tick()`.
- Added `platform_button_pressed_edge()` / `platform_button_is_held()` to `platform_hal.h`, since nothing in the HAL modeled the physical button both the pairing flow and factory-reset confirmation depend on.
- Battery percentage is now defensively clamped to 0-100 in `tracker_core_tick()`.

**Testing:**
- Added `tests/test_tracker.c` (wired into `CMakeLists.txt` as a `ctest` target) covering: advertisement-ID determinism and rotation across epochs, that `tracker_crypto_reset()` actually overwrites the stored key rather than reusing it, anti-stalking alert timing (no false positive just under the threshold, fires at/after it, clears when the owner returns, no alert without motion), and that Ring/Factory-Reset commands are correctly rejected on insufficiently-secure links and correctly accepted once the security/physical-confirmation requirements are met.
- To make that testable at all, added stub-only setters (`ble_adapter_stub_set_security_level`, `ble_adapter_stub_set_owner_connected`, `platform_hal_stub_press_button`, `platform_hal_stub_hold_button`) - the stubs previously hardcoded an always-authenticated, always-connected link, so the denial paths could never be exercised or demonstrated.
- Expanded the `main.c` demo to actually simulate a phone app sending Ring and Factory Reset commands, showing the reset being correctly refused and then accepted.

**Still stubs that need real hardware/vendor SDK before shipping** (see Production checklist below for the full list): `platform_rng()` and `platform_hmac_sha256_truncated()` in `platform_hal_stub.c` are demo-only, not cryptographically secure; `ble_adapter_stub.c` and `platform_hal_stub.c` need real vendor BLE stack and driver implementations.

## Suggested hardware

- BLE SoC: Nordic nRF52832/nRF52840/nRF5340, TI CC2642, Renesas/Dialog DA14531, Silicon Labs EFR32
- Motion sensor: LIS2DW12, ADXL362, BMI270
- Battery: CR2032 or small rechargeable LiPo
- Alert: piezo buzzer
- Security: hardware RNG, protected flash, debug lock, signed DFU

## Production checklist

- Enable secure boot / signed DFU
- Lock SWD/JTAG debug in production
- Store secret keys in protected flash or secure element
- Use hardware RNG
- Require physical button press for pairing/factory reset
- Require encrypted + authenticated BLE owner sessions
- Enable anti-stalking audible alerts
- Verify app compliance for iOS and Android background BLE behavior


## Components
- SoC nRF54L15 
- Antenna Johanson 2450AT07A0100
- HF crystal32MHz, load capacitance CL = 6–9pF
- LF clockInternal LFRC (±250ppm after periodic HFXO calibration) for the AirTag tracker; add an external 32.768kHz LFXO for ERing
- RF matching networkPi (shunt-series-shunt) footprint, values TBD per device
- NFCUse the nRF54L15's built-in NFC-A tag hardware
- PowerCR2032 primary lithium coin cell, direct connection — no PMIC
- AccelerometerST LSM6DSOX or Bosch BMA400 (either works; less power-critical here than on the ring)
- BuzzerPiezo buzzer driven directly off a GPIO pin
- Precision findingConsider using Bluetooth Channel Sounding (supported by the nRF54L Series, part of the Bluetooth 6.0 spec) instead of adding a separate UWB chip