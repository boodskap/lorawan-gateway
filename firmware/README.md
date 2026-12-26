# Firmware

ESP-IDF 5.5.1 for the ESP32-S3-WROOM-1-N16R2.

    idf.py build                    # the settings are in sdkconfig.defaults
    idf.py -p PORT flash monitor

## Which module

The circuit board uses the **N16R2** module (16 MB flash, 2 MB PSRAM), which is rated up to 85 °C. Many development boards carry the **N16R8**, whose memory is connected in another way. With the normal build it restarts again and again. Use this for it:

    idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.n16r8" build

Delete `sdkconfig` and `build` when you change from one to the other. Both builds compile. Neither has run on a board.

## Tests

Tests of the logic run on a computer, without the board:

    cmake -S core -B /tmp/t && cmake --build /tmp/t && ctest --test-dir /tmp/t

| File | What it does |
|---|---|
| `main/main.c` | Start, light, battery rule, restart when no server answers |
| `main/radio.c`, `conc_tx.c`, `radioplan.c` | The radio card: eight channels in, answers out |
| `main/lbsfwd.c` | LoRa Basics Station link to the server |
| `main/net.c` | 4G and Wi-Fi, one switched on at a time |
| `main/web.c`, `page.html` | The set-up page |
| `main/ota.c` | Signed updates. Off unless you build with your own key |
| `main/power.c`, `settings.c`, `sv.h` | Battery voltage, saved settings, watchdog |
| `main/board.h` | Pins |
| `core/` | Logic without hardware: channel plan, limits, link choice, battery rule, messages |

## Updates over the internet

They are off in the normal build. To use them, make your own signing key once, keep it secret, and never commit it:

    espsecure.py generate_signing_key --version 2 --scheme rsa3072 signing_key.pem
    idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.updates" build

Raise the version in `CMakeLists.txt`, put `build/lorawan_gateway.bin` on an https server, and enter its address on the set-up page. The gateway looks once a day, takes only a higher version signed with your key, and goes back to the old one if the new one does not reach the LoRaWAN server within 30 minutes.
