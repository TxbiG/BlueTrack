# Private App GATT Design

Use a custom 128-bit service UUID generated for your product.

Example characteristics:

| Characteristic | Direction | Security | Purpose |
|---|---|---|---|
| Battery | Notify/Read | Encrypted | Battery percentage or bucket |
| Ring | Write | Authenticated LESC | Make tracker beep |
| Status | Notify/Read | Authenticated LESC | Motion, separated state, firmware version |
| Factory Reset | Write | Authenticated LESC + physical confirm | Reset ownership |
| DFU Control | Write/Notify | Authenticated LESC | Signed firmware update control |

Advertisements should contain only protocol version, rotating anonymous ID, battery bucket, and minimal safety flags.
