# Work of others in this repository

Our own files are under the [MIT licence](LICENSE). These parts keep their own licences:

| Where | From | Licence | Changed by us |
|---|---|---|---|
| `firmware/core/` (all but `gw_logic` and `test_in865.c`) | [esp32p4-lora](https://github.com/Bucknalla/esp32p4-lora) | [Apache-2.0](firmware/core/LICENSE-APACHE-2.0.txt) | Yes: channels, power and sending-time limits for India |
| `firmware/main/conc_tx.*`, `lbsfwd.*`, `radio_pkt.h`, `radio_tx.h` | esp32p4-lora | Apache-2.0 | Yes: SX1302 card on the ESP32-S3, 4G, ChirpStack |
| `firmware/components/lgw_port/`, `sx1302_hal/port/` | esp32p4-lora | Apache-2.0 | Yes: for the ESP32-S3, with the card's temperature sensor |
| `firmware/components/sx1302_hal/` | [Semtech sx1302_hal](https://github.com/Lora-net/sx1302_hal) V2.1.0 | [Revised BSD](firmware/components/sx1302_hal/LICENSE.TXT) | Yes: see [its notes](firmware/components/sx1302_hal/README.md) |
| `firmware/components/esp_modem/` 2.1.0, `esp_websocket_client/` 1.9.0 | [Espressif esp-protocols](https://github.com/espressif/esp-protocols) | Apache-2.0 | No |
| `hardware/pcb/lib/boodskap.pretty/ESP32-S3-WROOM-1_0.3mm`, `LoRaWAN_card_miniPCIe`, `USB_C_edge`, `JST_VH_2pin` | [KiCad footprints](https://gitlab.com/kicad/libraries/kicad-footprints) | CC BY-SA 4.0, with KiCad's exception for designs | Yes: drill and pad sizes, outlines and names |

3D models of standard parts in the board's STEP file and pictures come from KiCad's library, with the same licence and exception. The firmware also needs [ESP-IDF](https://github.com/espressif/esp-idf) 5.5.1 (Apache-2.0), which is not in this repository.
