#!/usr/bin/env python3
"""Adds this board's own parts to the library of the shared board kit:  python3 extra_parts.py KIT_FOLDER FOLDER_WITH_KICADS_FOOTPRINTS
- the radio card's 52 contacts, named as in Seeed's pinout picture of the WM1302 (SPI type)
- a 3-pin switching regulator
- KiCad's footprints of the module, the card socket and the USB socket, with small changes (see the end)
- simple 3D models of the card, its socket and two plugs. Heights marked (est) are estimates (needs: pip install cadquery)"""
import pathlib, re, sys
lib = pathlib.Path(sys.argv[1]) / "lib"
CARD = {2: "3V3", 24: "3V3", 39: "3V3", 41: "3V3", 52: "3V3", 8: "SX1262_BUSY", 10: "SX1262_RESET", 19: "1PPS", 22: "SX1302_RESET", 25: "SX1262_CSN", 30: "I2C_SCL",
        31: "SX1262_IO2", 32: "I2C_SDA", 33: "SX1262_IO1", 36: "USB_D-", 38: "USB_D+", 45: "SPI_CLK", 47: "SPI_MISO", 49: "SPI_MOSI", 51: "SX1302_CSN"}
for i in (4, 9, 15, 18, 21, 26, 27, 29, 34, 35, 37, 40, 43, 50): CARD[i] = "GND"
FX = "(effects (font (size 1.27 1.27)))"; HID = "(effects (font (size 1.27 1.27)) (hide yes))"
def symbol(name, pins, half):
    rows = max(sum(p[3] == s for p in pins) for s in "LR"); top = 2.54 * (rows // 2)
    out = [f'(symbol "{name}" (exclude_from_sim no) (in_bom yes) (on_board yes)'] + [f'(property "{k}" "{v}" (at 0 {y:.2f} 0) {e})' for k, v, y, e in
           (("Reference", "U", top + 3.81, FX), ("Value", name, top - 2.54 * rows - 1.27, FX), ("Footprint", "", 0, HID), ("Datasheet", "", 0, HID), ("Description", "", 0, HID))]
    out.append(f'(symbol "{name}_0_1" (rectangle (start {-half} {top + 2.54:.2f}) (end {half} {top - 2.54 * rows:.2f}) (stroke (width 0.254) (type default)) (fill (type background))))')
    out.append(f'(symbol "{name}_1_1"'); k = {"L": 0, "R": 0}
    for num, nm, typ, side in pins:
        y = top - 2.54 * k[side]; k[side] += 1; x, a = (-half - 2.54, 0) if side == "L" else (half + 2.54, 180)
        out.append(f'(pin {typ} line (at {x} {y:.2f} {a}) (length 2.54) (name "{nm}" {FX}) (number "{num}" {FX}))')
    return "\n".join(out) + "))\n"
new = symbol("LoRaWAN_card_miniPCIe", [(str(i), CARD.get(i, "NC"), "passive", "L" if i % 2 else "R") for i in range(1, 53)], 15.24)
new += symbol("DCDC_3pin", [("1", "IN", "passive", "L"), ("2", "GND", "passive", "L"), ("3", "OUT", "power_out", "R")], 7.62)
f = lib / "boodskap.kicad_sym"; t = f.read_text()
if "LoRaWAN_card_miniPCIe" not in t: f.write_text(t.rstrip()[:-1] + new + ")\n")
def change(folder, name, new_name, models, silk=lambda x1, y1, x2, y2: True, court=None, swap=()):
    """Copies a footprint. silk: which printed lines stay; court: a new outline of the occupied area; models: 3D files in lib/3d"""
    t = (pathlib.Path(sys.argv[2]) / (folder + ".pretty") / (name + ".kicad_mod")).read_text().replace(f'"{name}"', f'"{new_name}"', 1)
    for a, z in swap: t = t.replace(a, z)
    def line(m):
        p = [float(v) for v in re.search(r"\(start ([-\d.]+) ([-\d.]+)\)\s*\(end ([-\d.]+) ([-\d.]+)\)", m[0]).groups()]
        if '"F.CrtYd"' in m[0] and court: return ""
        return m[0] if '"F.SilkS"' not in m[0] or silk(*p) else ""
    t = re.sub(r"\n\t\(fp_line.*?\n\t\)", line, t, flags=re.S)
    if court:
        x1, y1, x2, y2 = court
        t = t.rstrip()[:-1] + f'(fp_rect (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.05) (type solid)) (fill no) (layer "F.CrtYd"))\n)\n'
    if models:
        t = re.sub(r"\n\t\(model.*?\n\t\)", "", t, flags=re.S)
        t = t.rstrip()[:-1] + "".join(f'(model "${{KIPRJMOD}}/lib/3d/{m}" (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))\n' for m in models) + ")\n"
    (lib / "boodskap.pretty" / (new_name + ".kicad_mod")).write_text(t)
# 0.3 mm holes under the module in place of 0.2 mm, which cheap makers charge extra for; nothing printed beyond the board's edge
change("RF_Module", "ESP32-S3-WROOM-1", "ESP32-S3-WROOM-1_0.3mm", None, silk=lambda *p: min(p[1], p[3]) > -6, swap=[("(drill 0.2)", "(drill 0.3)")])
# only the socket itself counts as occupied: flat resistors may lie under the card
change("Connector_PCBEdge", "BUS_PCI_Express_Mini_Full", "LoRaWAN_card_miniPCIe", ["miniPCIe_socket.step", "LoRaWAN_card.step"], court=(-16.3, -5.6, 16.3, 5.6), swap=[("(size 0.6 2)", "(size 0.4 2)")])   # 0.4 mm leaves more room against solder bridges
change("Connector_USB", "USB_C_Receptacle_HRO_TYPE-C-31-M-12", "USB_C_edge", ["USB_C.step"], silk=lambda *p: False)
change("Connector_JST", "JST_VH_B2P-VH-B_1x02_P3.96mm_Vertical", "JST_VH_2pin", ["VH_2pin.step"])

import cadquery as cq
C = lambda r, g, b: cq.Color(r / 255, g / 255, b / 255)
BLACK, METAL, GOLD, WHITE = C(22, 24, 28), C(196, 199, 204), C(214, 176, 70), C(235, 236, 238)
def box(x1, y1, z1, x2, y2, z2): return cq.Workplane("XY").box(x2 - x1, y2 - y1, z2 - z1, centered=False).translate((x1, y1, z1))
D3 = lib / "3d"; GAP = 2.7     # from our board to the card's underside: the slot's floor is 2.6 mm high in the published model of the 5.2 mm socket
a = cq.Assembly(name="Socket"); a.add(box(-15, -3.4, 0, 15, 4.2, 5.2).cut(box(-13.2, 0, GAP - .1, 13.2, 5, GAP + 1.1)), color=BLACK); a.export(str(D3 / "miniPCIe_socket.step"))
card = box(-15, 4.3, GAP, 15, 51, GAP + 1).union(box(-12.9, .4, GAP, 12.9, 4.3, GAP + 1))
for x in (-12.1, 12.1): card = card.cut(cq.Workplane("XY").circle(1.3).extrude(10).translate((x, 48.05, 0)))
a = cq.Assembly(name="Radio card"); a.add(card, color=BLACK); a.add(box(-14.2, 5.5, GAP + 1, 14.2, 44, GAP + 3), color=METAL)   # shield (est)
a.add(cq.Workplane("XY").circle(1.3).extrude(1.2).translate((-5, 47.5, GAP + 1)), color=GOLD); a.export(str(D3 / "LoRaWAN_card.step"))
a = cq.Assembly(name="USB"); a.add(box(-4.47, -3.65, .05, 4.47, 3.65, 3.2).edges("|Y").fillet(1.2).cut(box(-3.9, -4, .7, 3.9, 0, 2.6)), color=METAL); a.export(str(D3 / "USB_C.step"))
a = cq.Assembly(name="VH"); a.add(box(-1.95, -4.8, 0, 5.91, 3.7, 9.2).cut(box(-1.2, -3.9, 2, 5.16, 2.9, 10)), color=WHITE)
for x in (0, 3.96): a.add(box(x - .55, -.55, -3.4, x + .55, .55, 8), color=METAL)
a.export(str(D3 / "VH_2pin.step"))
