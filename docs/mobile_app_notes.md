# iOS and Android App Notes

## iOS

Use Swift and CoreBluetooth for private-app mode.

Recommended app features:

- Scan for service UUID
- Connect and bond with tracker
- Require user account login before ownership transfer
- Ring tracker
- Read battery/status
- Configure lost mode
- Perform signed firmware updates

Note: iOS background BLE scanning is limited. Design UX around foreground nearby finding unless you have appropriate entitlements and app behavior.

## Android

Use Kotlin and Bluetooth LE APIs. Consider Companion Device Manager for smoother association.

Recommended app features:

- Nearby scanning
- Secure pairing
- Battery/status read
- Ring command
- Firmware update
- Unknown tracker detection UX for safety

## Apple Find My / Google Find Hub

Apple Find My support requires Apple's official accessory program and certification.
Google Find Hub support requires official Fast Pair / Find Hub implementation and ecosystem requirements.
