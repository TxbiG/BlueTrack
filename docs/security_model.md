# Security Model

## Threats addressed

- Passive tracking using fixed BLE identifiers
- Unauthorized owner commands
- Lost-device impersonation
- Debug-port extraction in production
- Silent stalking misuse

## Controls

- Rotating anonymous advertisement IDs
- BLE private address rotation hook
- LE Secure Connections with MITM and bonding for owner GATT
- Physical button required for pairing window
- Anti-stalking separated/moving audible alert
- No owner PII in BLE advertisements
- Signed DFU placeholder
- Secure storage placeholder for device secret

## Do not ship without replacing stubs

- Replace demo pseudo-HMAC with real cryptography
- Replace host RNG with hardware RNG
- Replace storage stub with protected flash/secure element
- Replace BLE adapter with certified SDK implementation
- Enable debug lock/readout protection
