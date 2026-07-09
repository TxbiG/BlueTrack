# Getting Started with BlueTrack

A quick guide to building, running, and understanding the BlueTrack secure item tracker firmware.

## Prerequisites

### For Host-Mode Demo (Linux/macOS/Windows)

- **C compiler**: GCC, Clang, or MSVC
- **CMake**: Version 3.10 or higher (optional, for easier builds)
- **Git**: For cloning the repository

### For Real Firmware Development

- **BLE SoC toolchain**: 
  - Nordic nRF5 SDK (for nRF52832/nRF52840/nRF5340)
  - TI CC2642 SDK
  - Silicon Labs Simplicity Studio
  - Or equivalent for your chosen SoC
- **ARM GCC**: For cross-compilation to ARM Cortex-M

## Building the Host-Mode Demo

### Option 1: Using CMake (Recommended)

```bash
# Clone the repository
git clone https://github.com/TxbiG/BlueTrack.git
cd BlueTrack

# Configure and build
cmake -S . -B build
cmake --build build

# Run the demo
./build/secure_tracker_demo

# Run tests
ctest --test-dir build
```

### Option 2: Direct GCC Compilation

```bash
gcc -std=c11 -Wall -Wextra -Iinclude -o secure_tracker_demo \
  src/main.c src/tracker_core.c src/tracker_crypto.c src/anti_stalking.c src/owner_pairing.c \
  src/motion_sensor.c src/battery.c src/platform_hal_stub.c src/ble_adapter_stub.c src/tracker_network.c \
  src/networks/private_app/private_ble.c src/networks/private_app/private_gatt.c \
  src/networks/apple_find_my/apple_find_my_adapter.c src/networks/google_find_hub/google_find_hub_adapter.c

./secure_tracker_demo
```

## Running the Host-Mode Demo

The `secure_tracker_demo` simulates:
- Tracker firmware initialization and periodic ticks
- Owner pairing flow (requires button press)
- Ring commands (beep/buzzer)
- Factory reset with physical confirmation
- Battery and motion sensor updates
- Anti-stalking separation detection

### Demo Walkthrough

```bash
$ ./build/secure_tracker_demo
=== BlueTrack Secure Item Tracker Demo ===
Starting tracker simulation...

[Tracker initialized]
Time: 0ms | Battery: 100% | State: Unpaired

[Simulating button press to open pairing window...]
Time: 50ms | Pairing window open (60s)

[Simulating owner connection...]
Time: 100ms | Owner connected & bonded
Time: 100ms | State: Paired & Owned

[Simulating ring command from phone app...]
Time: 200ms | BUZZ! Ring command executed
Time: 200ms | State: Ringing

[Motion detected - separation alert...]
Time: 500ms | ALERT: Separated from owner

[Simulating factory reset with physical confirmation...]
Time: 1000ms | Factory reset initiated
...
```

## Understanding the Codebase

### Directory Structure

```
BlueTrack/
├── src/
│   ├── main.c                          # Host-mode demo entry point
│   ├── tracker_core.c                  # Main tracker state machine
│   ├── tracker_crypto.c                # Cryptographic operations (stubs)
│   ├── anti_stalking.c                 # Separation detection & alerts
│   ├── owner_pairing.c                 # Owner pairing state machine
│   ├── battery.c                       # Battery level abstraction
│   ├── motion_sensor.c                 # Motion detection
│   ├── platform_hal_stub.c             # Hardware abstraction (stubs for host mode)
│   ├── ble_adapter_stub.c              # BLE transport layer (stubs for host mode)
│   ├── tracker_network.c               # Network command routing
│   └── networks/
│       ├── private_app/
│       │   ├── private_ble.c           # Private BLE advertising
│       │   └── private_gatt.c          # Private GATT services
│       ├── apple_find_my/
│       │   └── apple_find_my_adapter.c # Apple Find My integration (stub)
│       └── google_find_hub/
│           └── google_find_hub_adapter.c # Google Find Hub integration (stub)
├── include/                            # Public header files
├── tests/                              # Unit tests
├── docs/                               # Documentation
└── CMakeLists.txt                      # CMake build configuration
```

### Key Concepts

#### 1. **Tracker State Machine** (`tracker_core.c`)
The tracker cycles through states:
- **Unpaired**: Awaiting owner pairing
- **Paired & Owned**: Normal operation
- **Ringing**: Active alert response
- **Separated**: Motion-detected separation alert

#### 2. **Owner Pairing** (`owner_pairing.c`)
- Pairing initiated by physical button press
- Uses LE Secure Connections (LESC) with MITM protection
- Owner authenticates via iOS/Android app
- Bonding stores secure link key

#### 3. **Anti-Stalking** (`anti_stalking.c`)
- Detects when tracker is separated from owner (motion + distance)
- Triggers audible alert after configurable delay
- Prevents silent tracking misuse

#### 4. **Private BLE App Mode** (`networks/private_app/`)
- Custom GATT characteristics for owner commands
- Encrypted + authenticated connections
- Ring, read battery, perform firmware updates

### Core APIs

#### Main Tracker Loop

```c
#include "tracker_core.h"

int main() {
    tracker_core_init();
    
    while (1) {
        // Call once per tick (e.g., 100ms)
        tracker_core_tick();
        
        // Optional: read state
        tracker_state_t state = tracker_core_get_state();
        uint8_t battery = tracker_core_get_battery();
    }
}
```

#### Initiating Owner Pairing

```c
#include "owner_pairing.h"

// Called when physical button is pressed
void on_button_press() {
    owner_pairing_open_window();  // 60-second pairing window
}

// Phone app detects tracker and initiates bonding
```

#### Ring Command (from app)

```c
#include "tracker_network.h"

// GATT write callback in your BLE adapter
void on_gatt_ring_command(const uint8_t *data, size_t len) {
    tracker_network_handle_ring_command(data, len);
    // Triggers buzzer if authenticated
}
```

#### Check Anti-Stalking Status

```c
#include "anti_stalking.h"

bool is_separated = anti_stalking_is_separated();
if (is_separated) {
    buzzer_on();  // Alert user to separated device
}
```

## Integrating with Real Hardware

### Step 1: Replace Stub Files

Replace the host-mode stubs with your BLE SoC SDK:

| Stub File | Replace With | Purpose |
|-----------|--------------|---------|
| `src/platform_hal_stub.c` | Vendor HAL | RNG, HMAC, secure storage, GPIO |
| `src/ble_adapter_stub.c` | Vendor BLE SDK | BLE advertising, GATT, bonding |

### Step 2: Implement Required Functions

**In `platform_hal.c`:**
```c
// Real hardware RNG
void platform_rng(uint8_t *buffer, size_t len) {
    // Use SoC hardware RNG, not rand()
}

// Real HMAC-SHA256 (truncated to 4 bytes)
void platform_hmac_sha256_truncated(
    const uint8_t *secret, size_t secret_len,
    const uint8_t *message, size_t message_len,
    uint8_t *out_4_bytes) {
    // Use real cryptography library (mbedTLS, WolfSSL, etc.)
}

// Secure key storage
void platform_store_owner_secret(const uint8_t *secret_16bytes) {
    // Write to protected flash or secure element
}

void platform_load_owner_secret(uint8_t *out_16bytes) {
    // Read from protected flash or secure element
}

// Physical button API
bool platform_button_is_held() {
    // Return GPIO state
}
```

**In `ble_adapter.c`:**
```c
// Advertising
void ble_adapter_start_advertising(
    const uint8_t *adv_data, size_t adv_len) {
    // Use vendor BLE SDK to broadcast
}

// GATT callbacks
void ble_adapter_set_gatt_write_callback(
    ble_adapter_gatt_write_fn callback) {
    // Register callback for incoming GATT writes
}
```

### Step 3: Update Build Configuration

Modify `CMakeLists.txt` or your firmware build script:
```cmake
# Remove stubs
# target_sources(secure_tracker_demo PRIVATE src/platform_hal_stub.c src/ble_adapter_stub.c)

# Add real implementations
target_sources(secure_tracker_firmware PRIVATE 
    src/platform_hal_nrf52.c
    src/ble_adapter_nrf5_sdk.c
)

# Link vendor SDK libraries
target_link_libraries(secure_tracker_firmware PRIVATE nrf5_sdk)
```

### Step 4: Production Checklist

Before shipping, complete the **Production Checklist** in [README.md](../README.md#production-checklist):
- [ ] Enable secure boot / signed DFU
- [ ] Lock SWD/JTAG debug in production
- [ ] Store secret keys in protected flash or secure element
- [ ] Use hardware RNG
- [ ] Require physical button press for pairing/factory reset
- [ ] Require encrypted + authenticated BLE owner sessions
- [ ] Enable anti-stalking audible alerts

## Running Tests

Unit tests are included in `tests/test_tracker.c`:

```bash
# Run via CMake
ctest --test-dir build --verbose

# Or run directly (if built with GCC)
gcc -std=c11 -Wall -Wextra -Iinclude -o run_tests \
  tests/test_tracker.c src/tracker_core.c src/tracker_crypto.c \
  src/anti_stalking.c src/owner_pairing.c src/battery.c \
  src/motion_sensor.c src/platform_hal_stub.c src/ble_adapter_stub.c \
  src/tracker_network.c src/networks/private_app/private_ble.c \
  src/networks/private_app/private_gatt.c

./run_tests
```

### Test Coverage

- Advertisement ID rotation across epochs
- Tracker state transitions
- Owner pairing flow
- Ring command authentication
- Factory reset confirmation
- Battery clamping (0-100%)
- Separation detection

## Next Steps

1. **Read the Security Model**: [security_model.md](security_model.md)
2. **Understand GATT Design**: [gatt_private_app.md](gatt_private_app.md)
3. **Mobile App Integration**: [mobile_app_notes.md](mobile_app_notes.md)
4. **Choose Hardware**: See *Suggested hardware* in [README.md](../README.md#suggested-hardware)
5. **Implement Real HAL**: Replace stubs with your vendor SDK

## Troubleshooting

### Build Fails: "undefined reference"
- Ensure all source files are included in `CMakeLists.txt` or GCC command
- Check that headers in `include/` are being searched (`-Iinclude`)

### Demo Crashes or Hangs
- Run under a debugger: `gdb ./build/secure_tracker_demo`
- Check that `tracker_core_tick()` is called regularly (not starved)

### Tests Fail
- Ensure `ctest` can find the test executable
- Check test output: `ctest --test-dir build --verbose`

### Real Hardware Issues
- Verify your BLE SDK is initialized before calling `ble_adapter_*` functions
- Check that `platform_hal_*` stubs are properly replaced with real implementations
- Enable debug logs in your HAL layer to trace execution

## Support & Contributing

- **Issues**: [GitHub Issues](https://github.com/TxbiG/BlueTrack/issues)
- **Documentation**: See `docs/` directory
- **Code Style**: C11, POSIX-compatible, no external dependencies in core

Happy building! 🚀
