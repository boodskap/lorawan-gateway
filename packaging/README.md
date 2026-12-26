# Packaging for the solar LoRaWAN gateway

A snug cardboard box with a custom thermocol (EPS) insert, cut from flat sheets. Any box maker can make the box, and the sheets need no mould.

> **This is a design. No box or sheet has been cut, and nothing has been drop-tested.** Make one by hand from the paper patterns first, try the fit, and change what does not suit.

![The open box from above, with the solar LoRaWAN gateway and its parts in their pockets](../docs/images/packaging_open.png)

![The package taken apart: top sheet, contents, pocket sheets, bottom sheet and box](../docs/images/packaging_exploded.png)

## The box

| | |
|---|---|
| Inside | 345 x 340 x 200 mm |
| Outside, about | 358 x 353 x 226 mm |
| Type | Regular slotted box, FEFCO 0201, closed with tape |
| Cardboard | 5-ply (B and C flute, about 6.5 mm) |
| Weight when packed, estimated | 3.6 kg. By volume (÷ 5000) a courier may count 5.7 kg |

[`box.dxf`](box.dxf) is the flat box for the box maker. Red is cut and blue is creased. Allowances for the creases differ between machines, so let the maker check the inside size.

## The thermocol sheets

| Sheet | Thickness | File |
|---|---|---|
| 1. Bottom sheet | 36 mm | [`1_bottom_sheet_36mm.dxf`](foam/1_bottom_sheet_36mm.dxf) |
| 2. Pocket sheet | 43 mm | [`2_pocket_sheet_43mm.dxf`](foam/2_pocket_sheet_43mm.dxf) |
| 3. Pocket sheet | 24 mm | [`3_pocket_sheet_24mm.dxf`](foam/3_pocket_sheet_24mm.dxf) |
| 4. Pocket sheet | 60 mm | [`4_pocket_sheet_60mm.dxf`](foam/4_pocket_sheet_60mm.dxf) |
| 5. Top sheet | 37 mm | [`5_top_sheet_37mm.dxf`](foam/5_top_sheet_37mm.dxf) |

All sheets are 345 x 340 mm, density 15 kg/m³. Sheet 1 goes in first. Each sheet is cut straight through, with a hot wire, a CNC cutter or a sharp knife. If a thickness is not sold, glue thinner sheets together with a glue made for EPS. Other glues dissolve it.

[`templates_full_size.pdf`](templates_full_size.pdf) has the box, what is printed on it, and every sheet at full size. Print it at 100 % and check the 100 mm line first. [`foam/stl`](foam/stl) has the sheets as 3D models.

The pockets follow the product with 0.5 mm of play. The wider notches are for your fingers. The holes in the top and bottom sheets are on purpose too: the product rests on the foam around them. Without them the foam would be too stiff for this weight, so do not fill them.

## What goes in

| Pocket | Contents |
|---|---|
| Solar LoRaWAN gateway | The complete unit, with its battery |
| Pole holders | The two printed holders, one on the other, with paper between them |
| Antenna and cable | LoRa antenna, outdoor cable and lightning arrester. The pocket is 240 x 40 mm and 80 mm deep, a size we assumed. Measure yours first |
| Small parts bag | Two steel hose clamps, four M4 x 20 mm screws with washers, plug for the spare cable gland |

The solar panel, its metal bracket, the pole and the SIM card are not in this package. The panel is made of glass and is almost twice as wide as this box, so it travels in the carton it is sold in. Do not strap the two together. A USB charger and cable are not included.

## Before you pack

1. Test the unit, and let it dry and cool.
2. Charge the battery to about 30 % at most, not full. A 12.8 V pack of this kind keeps nearly the same voltage when half empty, so count the charge you put in, and do not judge it by the voltage.
3. **Disconnect everything inside.** Open the lid, with no panel connected. Unplug the charger first and then the battery from the main board. Cover both plugs with tape. Take the 5 A fuse out of its holder at the battery, and put it in the small parts bag. Take out the SIM card.
4. **Check that the battery cannot move.** Stiff foam must fill all the space around it, and the four tray screws must be tight. It is almost half of the weight, and in a fall it presses on the tray and the lid with about 50 kg.
5. Close the lid with its ten screws. Plug both cable glands and put a cap on the antenna socket.
6. Write the name and password of the gateway's set-up Wi-Fi on a card, and put it in a closed envelope. Without the password the customer cannot set the gateway up.
7. Write on the card for the customer: **fit the LoRa antenna before you connect the battery. The fuse goes in after that, then the charger, and the covered panel comes last.** The assembly guide in this repository has the full order.
8. Put the unit in a thin polypropylene or paper bag, so that no foam crumbs get in. Smooth the bag flat, because the pocket is close.
9. Put every cable in a polypropylene or paper bag. Soft PVC cable and thermocol damage each other when they touch for a long time.

## Packing

1. Fold the box and tape its bottom.
2. Glue sheets 1 to 4 on top of each other with a glue made for EPS. That holds narrow bridges in place and saves time later.
3. Put the glued block in, with sheet 1 at the bottom.
4. Put every part in its pocket. Do not press: if it needs force, trim the foam.
5. Lay a card on top with the first steps, how to switch it on, and a link to this repository.
6. Put in the top sheet, sheet 5. The flaps should close flat, without bulging.
7. Close the box with tape and shake it. Nothing may move.

## How well it protects

The solar LoRaWAN gateway sits 35 mm or more from the cardboard on every side. In a fall from 76 cm, the usual test height for parcels under 10 kg, the solar LoRaWAN gateway would feel about 50 to 60 g, by our calculation.

The calculation is for the first part in the table above alone, with foam that crushes at 100 kPa. It has not been tested. [How it was worked out](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md#how-well-it-protects)

## Sending the battery

The box holds one lithium battery (iron phosphate, 12.8 V, 6 Ah, 76.8 Wh, about 0.9 kg), built into the product. For shipping that is **UN 3481, lithium ion batteries contained in equipment**. It is more than ten times as large as the one in our sensors, but still below the 100 Wh limit that the simpler air rules set for a battery, as we understand them. They also allow no more than 20 Wh in each cell. A pack of four 6 Ah cells has 19.2 Wh in each, so check how yours is built. **Stick the battery mark on every box.** Its place is printed on the paper pattern.

Ask the seller of the battery for its UN 38.3 test summary before you buy. Without it, no carrier should take the box. In India, sending it by road is likely to be simpler than by air.

Rules change every year and carriers add their own. **Ask the carrier before you send one,** above all by air. [What we found](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md#sending-the-battery)

## Before you sell it

Fill in the maker's panel on the box. Check the rules for thermocol in your state, and do real drop tests. The [common packaging notes](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md) cover all of this, and materials that can replace thermocol.
