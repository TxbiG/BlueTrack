cmake_minimum_required(VERSION 3.16)
project(secure_tracker_demo C)
set(CMAKE_C_STANDARD 11)
add_executable(secure_tracker_demo
    src/main.c
    src/tracker_core.c
    src/tracker_crypto.c
    src/anti_stalking.c
    src/owner_pairing.c
    src/motion_sensor.c
    src/battery.c
    src/platform_hal_stub.c
    src/ble_adapter_stub.c
    src/tracker_network.c
    src/networks/private_app/private_ble.c
    src/networks/private_app/private_gatt.c
    src/networks/apple_find_my/apple_find_my_adapter.c
    src/networks/google_find_hub/google_find_hub_adapter.c
)
target_include_directories(secure_tracker_demo PRIVATE include)

# Host-mode unit tests (portable logic only - crypto, anti-stalking timing,
# access control - against platform_hal_stub.c, not real BLE hardware).
option(TRACKER_BUILD_TESTS "Build host-mode unit tests" ON)
if(TRACKER_BUILD_TESTS)
    enable_testing()
    add_executable(test_tracker
        tests/test_tracker.c
        src/tracker_core.c
        src/tracker_crypto.c
        src/anti_stalking.c
        src/owner_pairing.c
        src/motion_sensor.c
        src/battery.c
        src/platform_hal_stub.c
        src/ble_adapter_stub.c
        src/tracker_network.c
        src/networks/private_app/private_ble.c
        src/networks/private_app/private_gatt.c
        src/networks/apple_find_my/apple_find_my_adapter.c
        src/networks/google_find_hub/google_find_hub_adapter.c
    )
    target_include_directories(test_tracker PRIVATE include)
    add_test(NAME tracker COMMAND test_tracker)
endif()
