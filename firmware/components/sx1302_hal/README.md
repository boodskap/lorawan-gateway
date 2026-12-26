# Semtech's sx1302_hal for the ESP32-S3

- Source: https://github.com/Lora-net/sx1302_hal, V2.1.0, commit `4b42025d1751e04632c0b04160e0d29dbbb222a5`.
- Licence: Revised BSD (`LICENSE.TXT`). `libtools/*/tinymt32.*` is BSD-3-Clause, named in the file.
- First moved to ESP-IDF by [esp32p4-lora](https://github.com/Bucknalla/esp32p4-lora) (Apache-2.0), then changed by us.

[`patches/esp32-port.diff`](patches/esp32-port.diff) holds every difference between `libloragw`, `libtools` and Semtech's files:

| File | Change | Why |
|---|---|---|
| `loragw_spi.c`, `sx1250_spi.c`, `sx125x_spi.c`, `sx1261_spi.c` | Calls to Linux' SPI driver go to `lgw_port_spi_*` | There is no Linux here |
| `loragw_aux.c` | Waiting uses `lgw_port_wait_*`, and timeouts use a clock that never jumps | Setting the date over the internet must not break a timeout |
| `loragw_hal.c` | The temperature sensor may be missing | Some cards don't connect it |
| `loragw_hal.c` | Removal of doubled packets compares with a signed difference | Doubles were found in one order only |
| `loragw_hal.c` | No link files for the debug log | There is no file system |

Our own `port/lgw_sx1302_i2c.c` reads the card's temperature sensor over I2C, and `port/lgw_sx1302_stubs.c` answers for the parts that are left out: USB cards, GPS (class B) and Linux' I2C.

The compiler's `-Waddress` and format warnings are off for Semtech's files. Never run on real hardware by us.
