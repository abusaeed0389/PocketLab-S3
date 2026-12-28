# Device protocol

One JSON object per line (`\n`), over UART0 at 115200 baud or BLE.
BLE uses the Nordic UART service `6e400001-b5a3-f393-e0a9-e50e24dcca9e`
(write `...0002`, notify `...0003`). BLE clients must send `auth` first; five wrong PINs lock for 60 s.
BLE traffic is not encrypted: the PIN only stops casual access.

| Command | Reply events |
|---|---|
| `{"cmd":"auth","pin":"123456"}` | `hello` or `error` |
| `hello`, `info` | `hello` / `info` |
| `wifi.scan` | `wifi.scanning`, `wifi.net`..., `wifi.done` |
| `ble.scan` | `ble.scanning`, `ble.dev`..., `ble.done` |
| `ble.adv` (`on`) | `ble.adv` |
| `gpio.read`; `gpio.write` (`value` or `percent`) | `gpio` |
| `i2c.scan`, `spi.test`, `selftest` | `i2c`, `spi`, `selftest` |
| `uart.start` (`baud`), `uart.send` (`data`), `uart.stop` | `uart.open`, `uart.data`, `uart.closed` |
| `ir.keys`, `ir.send` (`index`) | `ir.keys`, `ir.sent` |

Errors: `{"ev":"error","cmd":"...","code":"..."}`.
