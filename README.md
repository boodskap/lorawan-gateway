# Solar LoRaWAN Gateway

An eight-channel LoRaWAN gateway that you can print and build yourself. It receives LoRaWAN sensors in the neighbourhood and passes their messages over **4G or Wi-Fi** to [The Things Network](https://www.thethingsnetwork.org) or to your own [ChirpStack](https://www.chirpstack.io) server. From there the readings can go on to [Boodskap](https://boodskap.io), an IoT platform. It runs on a solar panel and a built-in battery.

![A closed, light-colored case under a solar panel](docs/images/hero.png)

![Top and bottom of the main board](docs/images/pcb.png)

![The main board with its parts](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).
>
> Have someone qualified review the circuit board before you order it, and the battery, the mast and the earthing before you use them. Never mount it above a place where people walk, sit or park, and never near a power line.

## What it does

- **Hears eight channels at once**, at all LoRaWAN speeds, with a bought radio card (Semtech SX1302).
- **Sends the server's answers back**, so sensors can join and be configured. The power is capped for India.
- **4G and Wi-Fi.** One is the main link, and the other takes over if it fails.
- **Encrypted link** to the server with LoRa Basics Station, the protocol that The Things Network recommends.
- **Runs on sunlight.** By our calculation a 20 W panel is enough, and the battery lasts about four days without sun.
- **Looks after itself.** It restarts what hangs, and rests when the battery is low.
- **Built from modules.** Radio card, 4G board, charger, battery and antenna can each be replaced alone.

```mermaid
flowchart LR
  S[LoRaWAN sensors] -- LoRa --> G[This gateway]
  G -- 4G or Wi-Fi --> T[The Things Network]
  G -- 4G or Wi-Fi --> C[Your ChirpStack server]
  T --> B[Boodskap]
  C --> B
```

The Boodskap [sensors](https://github.com/boodskap/lora-receiver#sensors-that-work-with-it) can use this gateway when they are set to LoRaWAN. In home-receiver mode the gateway cannot understand them.

## Contents

[How it fits together](#how-it-fits-together) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Circuit board](#circuit-board) · [Wiring](#wiring) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Where to put it](#where-to-put-it) · [Setting it up](#setting-it-up) · [The light](#the-light) · [Power](#power) · [Windmill](#adding-a-windmill) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the gateway with its parts named](docs/images/cutaway.png)

![Exploded view of the gateway with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. The pole is drawn short, the panel and the bought boards are simplified, and cables are left out. The panel's metal bracket and the antenna's bracket are bought parts.

## Parts and cost

About **₹11,500 to ₹19,500** in all. Prices are from Indian shop listings in December 2026, before delivery. Those marked "est." are our estimates. Outdoor eight-channel gateways were listed in India at about ₹34,500 to ₹95,000.

| Part | About ₹ |
|---|---|
| Radio card **Seeed WM1302, SPI version, EU868 type** ([ElectroPi](https://www.electropi.in/wm1302-lorawan-gateway-module-spi-eu868-based-on-lora-concentrator-semtech-sx1302), [The Engineer Store](https://www.theengineerstore.in/products/wm1302-lorawan-gateway-module-based-on-sx1302)). Ask the seller to confirm that it covers 865 to 867 MHz. Not the USB version and not the US915 type | 2,450 to 4,500 |
| 4G board with SIMCom **A7672S**: 5 V supply, 3.3 V serial lines, PWRKEY pin, and a flat stick-on 4G antenna with cable | 1,000 to 2,000 (est.) |
| Main circuit board with its parts, from the [parts list](hardware/pcb/fabrication/lorawan_gateway_parts_list.csv) | 2,500 to 3,500 (est.) |
| Battery **12.8 V 6 Ah LiFePO4** with protection board (BMS) that has a temperature cut-off, at most 151 × 65 × 94 mm ([example](https://saurally.com/product/6ah-12-8v-lfp-lifepo4-battery-pack-with-bms/), measurements and cut-off not confirmed) | 1,300 to 2,000 |
| Solar panel **20 W for 12 V systems, open voltage below 25 V** ([example](https://www.moglix.com/solar-universe-india-20w-solar-panel/mp/msn2km142ge89v)) | 800 to 1,800 |
| Solar charger board, CN3722 type, that can be set to **14.4 V** and to 2 A or less | 300 to 600 (est.) |
| **5 A inline fuse** with holder, for the battery's plus wire | 50 (est.) |
| 868 MHz outdoor antenna of 2 to 3 dBi, outdoor cable, lightning arrester, U.FL to SMA socket cable | 1,000 to 2,000 (est.) |
| ASA filament, light color, about 1.1 kg | 1,100 to 1,400 (est.) |
| Screws, inserts, seals: see below | 400 to 500 (est.) |
| Metal panel bracket for the pole, 2 hose clamps, wires and plugs | 600 to 1,200 (est.) |

You also need a 4G SIM card with a data plan, a steel pole of 33 to 60 mm, and an earth connection.

| Screws and small parts | Qty | Where |
|---|---|---|
| M3 × 12 mm, stainless | 10 | Lid |
| M3 × 8 mm, stainless. Not longer | 8 | Tray to body, and board to tray |
| **M4 × 20 mm**, stainless, with washers | 4 | Pole holders. Shorter ones hold too few threads, and longer ones press on the plastic toward the battery |
| Brass melt-in inserts, M3, about 5.7 mm long, for 4 mm holes | 18 | Rim 10, body 4, tray 4 |
| Brass melt-in inserts, M4, about 8 mm long, for 5.6 mm holes | 4 | Back of the body |
| M2 × 10 mm screws with nuts, and spacers of about 2.7 mm | 2 | Far end of the radio card. The spacers go between card and board, so that the card lies level. Measure the gap first |
| M3 screws or cable ties | | 4G board and charger on the tray's grid |
| Silicone cord, soft, 3 mm | 0.8 m | Seal in the lid |
| Cable gland M16 | 2 | Panel cable, and one spare that must be plugged |
| Air valve M12 × 1.5 (breathes, keeps water out) | 1 | Floor |
| Stainless hose clamp, 12 mm wide, to suit the pole | 2 | Pole holders |

Insert sizes differ between makers. Try one in a test print first.

## Printing

The STL files in [`hardware/stl`](hardware/stl) already lie the right way up, and by our check none needs supports. The three `all_printed_parts` 3MF files are ready-arranged plates for a 256 mm bed. [The STEP file](hardware/lorawan_gateway_case.step) is for changes in CAD.

| File | Copies | Settings |
|---|---|---|
| `case_body` | 1 | 6 walls, 60% infill |
| `lid` | 1 | 5 walls, 60% infill |
| `pole_holder_print_2` | 2 | 6 walls, 50% infill |
| `tray` | 1 | 3 walls, 30% infill |

Use dry **ASA in white or light grey**, a 0.4 mm nozzle, 0.2 mm layers and a closed printer. PLA and PETG get too soft in a hot case. The body is large, so use a brim against lifting corners.

**Strength, simulated and not tested.** Nine load cases at 60 °C passed our target of twice the load. The lowest results were 2.17 for the weight after ten years and 2.45 for a sideways gust of 100 N (about 10 kg). We estimate about 65 N on the case in a wind of 180 km/h. A badly printed part would fail near that 100 N, so [test your prints](#1-test-the-prints). The screws, inserts, clamps, panel bracket and pole were not simulated.

## Circuit board

The pictures of the board are [at the top of this page](#solar-lorawan-gateway).

> [!IMPORTANT]
> The board is designed and checked on a computer only. Nobody has made or tested one. **Have someone qualified review it before you order it.** We advise a bench test of the radio card with an ESP32-S3 development board first.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/lorawan_gateway_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

- **Files:** [`hardware/pcb`](hardware/pcb) is a KiCad 9 project, 100 × 80 mm, two layers. In [`fabrication`](hardware/pcb/fabrication) are the Gerber files, parts list, placement list, schematic and assembly drawing.
- **On it:** the ESP32-S3 module with Wi-Fi, the socket for the radio card, 3.3 V and 5 V supplies, a 3 A fuse, protection against a reversed battery and against voltage spikes, and switches that turn the card and the 4G board off.
- **Radio card socket:** order **XUNPU PCIE-52P52H, 5.2 mm high** (LCSC C266899). The common 4.0 mm type does not fit: its side tabs sit 1 mm further in, and the card would lie about 1.5 mm above the board, too close to the parts under it. We compared published footprints and 3D models, not the maker's drawing, so check that first.
- **Processor:** the parts list names the **N16R2** module, which is rated up to 85 °C. The N16R8 on many development boards has the same pins but is rated only to 65 °C, and it needs [another build option](firmware/README.md#which-module).
- **Assembly:** let the board maker fit the processor, the USB socket and the card socket. They are hard to solder by hand. The order numbers in the parts list come from LCSC's catalogue. Check each part, its stock and its direction in the maker's preview.
- **Version 0.2** has 2 mm wide tracks for the battery, the chargers and the 4G board, and narrower pads at the card socket against solder bridges.
- **Another radio card** of the mini-PCIe kind (for example Elecrow LR1302) may use other pins. Compare its pin list with the schematic first.

## Wiring

The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

| From | To |
|---|---|
| Panel + and − | Charger board IN+ and IN− |
| Charger board BAT+ and BAT− | `SOLAR CHARGER` + and − (JST XH) |
| Battery +, **through the 5 A fuse within 10 cm of the battery** | `BATTERY 12V` + (JST VH) |
| Battery − | `BATTERY 12V` − |
| 4G board 5V, GND, RXD, TXD, PWRKEY | `4G BOARD` 5V, G, RXD, TXD, KEY (JST XH, 6-pin) |
| Radio card antenna plug | U.FL cable to the SMA socket in the case floor |

Use wire of at least 0.75 mm² for the battery, and 0.5 mm² for the panel and the charger.

> [!CAUTION]
> **Check plus and minus with a meter before every first connection.** Plugs are sold with either wire order. This battery can deliver enough current to melt wires and start a fire. The fuse on the board does not protect the wire before it, so never leave out the 5 A fuse at the battery. If you must change the battery's plug, cut and solder **one wire at a time**, because the two bare ends must never touch.

## Loading the firmware

You need [ESP-IDF 5.5.1](https://docs.espressif.com/projects/esp-idf/en/v5.5.1/esp32s3/get-started/). The USB socket is for the program and messages only and does not power the board, so connect the battery too. **Fit the antenna to the radio card first.**

```sh
cd firmware
idf.py build
idf.py -p PORT flash monitor
```

If the port does not appear, hold SET-UP while you connect the battery, then let go. The messages show the set-up Wi-Fi's name and password. Write them down. [More about the firmware](firmware/README.md), its tests, and signed updates over the internet.

## Assembly

> [!WARNING]
> **Keep the battery in another place until step 4.** Finish all soldering and insert melting first. Heat can set off a battery.

### 1. Test the prints

Do this before anything is inside. Work near the floor, wear eye protection, and stand to the side.

1. Melt in all inserts, straight and level with the surface. Let them cool, and check that a screw goes in easily and the insert does not turn.
2. Screw the two holders to the back and clamp the empty body to a pole, with the lid on. Tighten the hose clamps **until they do not slip, and no more**.
3. Pull with a luggage scale and a broad strap round the case: **20 kg sideways, 20 kg downward, and 20 kg away from the pole**.
4. Throw a part away if it cracks, creaks or shows white marks.

This is twice our design load, to make up for heat and age. Nobody has tried it on real parts yet.

### 2. Water test

Fit the glands, the SMA socket with its rubber ring, the air valve and the silicone cord. Put a dry paper towel inside, close the lid crosswise, and spray the case from all sides for ten minutes. The towel must stay dry. Plug any gland that has no cable.

### 3. Boards

1. **Set the charger first**, away from the battery: feed it 18 V from a bench supply that is limited to 0.5 A, and set its output to **14.4 V** with a good meter. Set the current to 2 A or less.
2. Screw the main board to the four tray posts. Fix the 4G board and the charger to the grid. No bare metal of one board may reach another.
3. Put the radio card in its socket and hold its far end with the two M2 screws and their spacers. The card must not bend. Plug in its antenna cable.
4. Put in the SIM card, with its PIN switched off. Stick the 4G antenna flat inside the side wall, away from the boards.
5. With a meter, check that plus and minus are not joined at `BATTERY 12V` and `SOLAR CHARGER`, then fit the 3 A fuse.

### 4. Battery

1. The battery stands on the step in the floor of the case. Fill any space around it with **stiff foam that does not hold water**, so that it cannot move. Never glue or screw it.
2. Put the tray over it and fasten the four screws. They go into the body's side posts and do not reach the battery.
3. Lead the wires so that no edge or screw presses on them.
4. Connect in this order: **both antennas, battery, charger, and the covered panel last**. Before the charger goes in, measure at `SOLAR CHARGER`: about +13 V on the + pin. If the sign is wrong, unplug the battery at once. To take it apart: panel, charger, battery.
5. Close the lid. Tighten the ten screws crosswise in two rounds, gently.

## Where to put it

- **High and free.** The antenna decides the range. Put it above roof level and at least 1 m from metal.
- **Panel above the case**, facing south in India, tilted about 15 to 25°, with no shadow at noon. It must shade the case.
- **The panel catches far more wind than the case**: about 300 N (30 kg) at 180 km/h by our estimate. Use a metal bracket and a pole that are made for this. Have the pole's fixing checked.
- **Cables go down first and then up** into the case, so that rain drips off the lowest point.
- **Lightning.** Have an electrician fit the arrester and earth both it and the mast with a short, thick wire, following local rules. An arrester does not protect against a direct strike. Do not work on the mast when a storm is near.
- **Never near a power line.** Keep more distance than the full length of pole and antenna. Work at height needs two people and fall protection.
- **Look at it** after every storm and twice a year: cracks, white marks, loose clamps, water, a swollen battery.

## Setting it up

1. Hold **SET-UP** for three seconds, or just switch on a new gateway. The light blinks fast.
2. Join the Wi-Fi `Gateway-xxxx` with the password you wrote down, and open `http://192.168.4.1`. It stays on for ten minutes.
3. Note the **Gateway EUI** at the top of the page.
4. Choose the link. Enter the SIM card's access point name (for example `airtelgprs.com` or `jionet`, ask your provider) or your Wi-Fi.
5. Enter the server as below and the antenna's gain in dBi, then save. The gateway restarts.

### The Things Network

1. In the [console](https://eu1.cloud.thethings.network/console), register a gateway with your EUI and the frequency plan **India 865-867 MHz (IN865)**.
2. Create an API key for it with only the right **"link as Gateway to a Gateway Server for traffic exchange"**.
3. On the set-up page choose The Things Network, address `eu1.cloud.thethings.network`, port `8887`, encrypted, and paste the key.

The public network has a [fair use limit](https://www.thethingsnetwork.org/forum/t/fair-use-policy-explained/1300) of 30 seconds of sending and 10 replies a day for each sensor. For products, use ChirpStack or a paid plan.

### ChirpStack

1. The gateway speaks to the ChirpStack **Gateway Bridge** with its `basic_station` backend. For ChirpStack's own [Docker set-up](https://github.com/chirpstack/chirpstack-docker), change the file name in the `chirpstack-gateway-bridge-basicstation` part of `docker-compose.yml` from `eu868.toml` to `in865.toml`.
2. Switch on the `in865` region in ChirpStack, and add a gateway with your EUI.
3. On the set-up page choose ChirpStack and enter your server's address and port, often `3001`.
4. **Use encryption on the internet.** Give the bridge a certificate and tick "Encrypted connection". Without it, others can read and change the traffic between gateway and server. An unencrypted link is only for a test in your own network.

## The light

The light is on the main board, so you see it only with the lid off. Do not open the case in the rain.

| Light | Meaning |
|---|---|
| One blink | Connected to the server |
| Two blinks | Internet works, but not the server. Check address, port and key |
| Three blinks | No internet. Check SIM card, access point name or Wi-Fi |
| Fast blinking | Set-up Wi-Fi is on |

If the server cannot be reached for two hours the gateway starts its internet link again, and after six hours it restarts fully.

## Power

These numbers are calculated from published values. None is measured.

| | Wi-Fi | 4G |
|---|---|---|
| Average power | 0.45 W | 0.6 W |
| Energy a day | 10.8 Wh | 14.4 Wh |
| Smallest panel at 3.5 hours of full sun | 4.7 W | 6.3 W |
| Battery alone | 5.7 days | 4.3 days |

The 20 W panel is meant to cover dark monsoon days with only 1.5 hours of sun. Below 12.0 V the gateway switches the radio and 4G off, and it starts again at 13.0 V. It still takes a little power then, so an almost empty battery is cut off by its own protection board after about a day.

## Adding a windmill

A gateway needs about a thousand times the power of a small sensor. The plug-in [windmill](https://github.com/boodskap/wind-charger) for our sensors gives 2 to 4 mW, which is 150 to 300 times too little here. By our estimate you need a propeller of about 0.5 m on an open roof with 2.5 m/s average wind.

The plug `2nd CHARGER` is ready for a bought windmill of about 10 W or more. It must bring **its own charger for 12.8 V LiFePO4 (14.4 V, 2 A at most) and its own brake or dump load**. Never connect a windmill, a panel or a mains supply to this plug directly.

## Limits and cautions

- **Battery.** Buy a pack from a known maker, with a BMS that stops charging below 0 °C and above its maker's limit. The gateway does not measure the battery's temperature, so this cut-off is needed. We have not simulated how hot the case gets. A failing battery gives off gas that can burn, and the small air valve cannot let much of it out. If the battery is swollen, hot, wet or smells, disconnect the panel if you can do so safely, and keep away. Do not mount the gateway on a wooden wall or next to anything that burns easily.
- **Heat inside the case has not been simulated or measured.** Sun, the charger and the electronics all warm it. The processor module is rated to 85 °C. Check the ratings of your radio card, 4G board, charger and battery, and measure the temperature inside on a hot day before you leave the gateway alone.
- **Never transmit without an antenna.** It can destroy the radio card.
- **Radio rules.** We read India's rule for 865 to 868 MHz (G.S.R. 853(E), 2021) only in summaries. The program therefore stays at 25 mW (16 dBm EIRP) and at most 10% sending time. It works only if you enter the true antenna gain. Above 4 dBi it only receives. Selling it needs type approval. **The channel plan is for India only.** Do not use it in other countries.
- **Not checked on hardware:** the power table for the radio card comes from Semtech's reference design, the 4G board's start-up differs between makers, and the timing of answers over slow 4G is unproven.
- **What it does not do:** class B sensors, GPS time, and FSK.
- **Do not rely on it for alarms** that protect life. The internet, the server, the battery or the radio can fail without anyone noticing.
- **Security.** The set-up Wi-Fi works only after someone presses the button inside the case. The server key and the Wi-Fi password are stored in the chip without encryption, so somebody who steals the gateway can read them. Delete its API key if that happens.
- **Children.** Small screws and the battery are not for children.

## Packaging

![The open box from above, with the solar LoRaWAN gateway and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 345 x 340 x 200 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- Radio card, ESP32-S3 and both servers on a bench for a week, beside a Raspberry Pi with the same card.
- Power, charging and temperature on real units through a summer and a monsoon.
- Case, holders, screws and clamps until they break, new and after a year in the sun. Then a wind tunnel.
- Rain and dust tightness, and surges on the antenna and panel cables.

**Improve**

- One board with the charger, the 4G module and a battery temperature sensor on it.
- Our own radio board with the newer SX1303 chip, once volumes justify it.
- A moulded or aluminium case with a pressure-equalizing vent and outdoor plugs.
- Encrypted storage, secure start, signed updates with your own key, and a password and server key set per unit at the factory.
- Channel plans for other countries.

**Standards and approvals to look at** (a starting point, we have not checked the design against them)

- Radio: equipment type approval (WPC ETA) and, for the 4G part, TEC and MTCTE in India. CE under the Radio Equipment Directive in Europe, FCC in the United States.
- Battery: IEC 62133-2 (IS 16046 in India), IEC 62619 and UN 38.3 for transport.
- Safety: IEC 62368-1. Case: IEC 60529 for the IP rating. Surges: IEC 61000-4-5.
- Lightning: IEC 62305. Wind load: IS 875 Part 3 in India.
- LoRaWAN: the LoRa Alliance's rules for its name and logo.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware`](firmware) | The program for the ESP32-S3, with [its own guide](firmware/README.md) |
| [`hardware`](hardware) | STL, 3MF and STEP files, the circuit board, and the design's source with its strength tests |
| [`docs`](docs) | Wiring diagram and pictures |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE) for our own files. The firmware contains work by Semtech, Espressif and the esp32p4-lora project under their own licences: see [THIRD_PARTY.md](THIRD_PARTY.md).
