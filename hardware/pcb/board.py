"""Main board of the solar LoRaWAN gateway: ESP32-S3, socket for a bought SX1302 card, supplies and plugs.
Pins as in firmware/main/board.h. Positions are the board's own x and y in millimetres, middle = 0, 0."""
from boardkit import Board, run
b = Board("lorawan_gateway", "LoRaWAN gateway", [(-50, -40), (50, -40), (50, 40), (-50, 40)], radius=3, version="0.2", date="2026-12-26",
          holes=[(-46, 36, 3.2), (-46.3, -8, 3.2), (13, 36, 3.2), (46, -28, 3.2), (-40.6, 28.05, 2.2), (-16.4, 28.05, 2.2)],
          notes=["Battery: 12.8 V lithium iron phosphate with its own protection. Chargers: bought modules set to 14.4 V.", "The USB socket is for programming only. It does not power the board."])
SOT, SMA = "Package_TO_SOT_SMD:SOT-23", "Diode_SMD:D_SMA"
def r(n, *a, **k): return b.res(f"R{n}", *a, **k)
def c(n, *a, **k): return b.cap(f"C{n}", *a, **k)

# ---- battery and chargers ----
B = "12.8 V battery, fused and protected against reversal"
b.add("J1", "Connector_Generic:Conn_01x02", "boodskap:JST_VH_2pin", "BATTERY 12V", {1: "RAW_PWR", 2: "GND"}, (-41, -34), 0, "B2P-VH", "JST VH socket, 2 pins", B, {1: "+", 2: "-"})
b.add("F1", "Device:Fuse", "Fuse:Fuseholder_Blade_Mini_Keystone_3568", "3 A mini blade", {1: "RAW_PWR", 2: "FUSED_PWR"}, (-5, -22), 0, "Keystone 3568, fuse 3 A", "Holder for a car fuse, mini size, with a 3 A fuse", B)
b.add("Q1", "Transistor_FET:AO3401A", SOT, "AO3401A", {1: "REV_GATE", 2: "VIN_PWR", 3: "FUSED_PWR"}, (11, -20.4), 180, "AO3401A", "P-channel MOSFET 30 V", B)
b.add("D1", "Device:D_Zener", "Diode_SMD:D_SOD-123", "10V", {1: "VIN_PWR", 2: "REV_GATE"}, (16, -18), 90, "BZT52C10", "Zener diode 10 V, SOD-123", B)
r(1, "100k", {1: "REV_GATE", 2: "GND"}, (16, -13.8), 0, block=B)
b.add("D2", "Device:D_Zener", SMA, "SMAJ18A", {1: "VIN_PWR", 2: "GND"}, (21, -18), 90, "SMAJ18A", "Surge diode 18 V, one direction, SMA", B)
r(2, "1M", {1: "VIN_PWR", 2: "BATT_SENSE"}, (26, -19), 90, block=B); r(3, "220k", {1: "BATT_SENSE", 2: "GND"}, (29.5, -19), 90, block=B)
c(1, "100nF", {1: "BATT_SENSE", 2: "GND"}, (33, -19), 90, block=B)
B = "Chargers: solar, and a second one for a windmill"
b.jst("J2", "XH", 2, "SOLAR CHARGER", {1: "FUSED_PWR", 2: "GND"}, (-25, -34), 0, {1: "+", 2: "-"}, B)
b.jst("J3", "XH", 2, "2nd CHARGER", {1: "FUSED_PWR", 2: "GND"}, (-12, -34), 0, {1: "+", 2: "-"}, B)

# ---- supplies ----
B = "3.3 V for the processor and the card, 5 V for 4G"
CASE = "Converter_DCDC:Converter_DCDC_RECOM_R-78B-2.0_THT"
b.add("U2", "boodskap:DCDC_3pin", CASE, "3.3 V 2 A", {1: "VIN_PWR", 2: "GND", 3: "+3V3"}, (4, 9), 0, "R-78B3.3-2.0", "Switching regulator 3.3 V 2 A, 3 pins", B)
b.add("U3", "boodskap:DCDC_3pin", CASE, "5 V 2 A", {1: "VIN_PWR", 2: "GND", 3: "MAIN5_PWR"}, (4, -6), 0, "R-78B5.0-2.0", "Switching regulator 5 V 2 A, 3 pins", B)
c(2, "10uF", {1: "VIN_PWR", 2: "GND"}, (-1.5, 9), 90, "1206", "X7R 35 V", B); c(3, "10uF", {1: "VIN_PWR", 2: "GND"}, (-1.5, -6), 90, "1206", "X7R 35 V", B)
c(4, "22uF", {1: "+3V3", 2: "GND"}, (15, 9), 90, "1206", "X5R 10 V", B); c(5, "22uF", {1: "MAIN5_PWR", 2: "GND"}, (15, -6), 90, "1206", "X5R 10 V", B)

# ---- radio card ----
B = "Radio card in a mini-PCIe socket (SX1302, SPI type)"
n = {i: None for i in range(1, 53)}
n.update({i: "RADIO_PWR" for i in (2, 24, 39, 41, 52)}); n.update({i: "GND" for i in (4, 9, 15, 18, 21, 26, 27, 29, 34, 35, 37, 40, 43, 50)})
n.update({22: "RADIO_RESET", 45: "RADIO_SCK_C", 47: "RADIO_MISO", 49: "RADIO_MOSI", 51: "RADIO_CS", 30: "RADIO_SCL", 32: "RADIO_SDA", 25: "SX1262_CS"})
b.add("J6", "boodskap:LoRaWAN_card_miniPCIe", "boodskap:LoRaWAN_card_miniPCIe", "SX1302 card", n, (-28.5, -20), 0, "XUNPU PCIE-52P52H, 52 pins, 5.2 mm high", "Mini-PCIe socket for the bought radio card (WM1302 SPI, EU868 type)", B)
B = "Radio card: power switch and pull-ups"
b.add("Q2", "Transistor_FET:AO3401A", SOT, "AO3401A", {1: "RADIO_GATE", 2: "+3V3", 3: "RADIO_PWR"}, (-5, 3), 0, "AO3401A", "P-channel MOSFET 30 V", B)
r(4, "100k", {1: "+3V3", 2: "RADIO_GATE"}, (-5, 7), 0, block=B); c(6, "100nF", {1: "+3V3", 2: "RADIO_GATE"}, (-5, 10), 0, block=B)
b.add("Q3", "Transistor_FET:2N7002", SOT, "2N7002", {1: "RADIO_EN", 2: "GND", 3: "RADIO_DRV"}, (-5, 18), 0, "2N7002", "N-channel MOSFET", B)
r(5, "10k", {1: "RADIO_GATE", 2: "RADIO_DRV"}, (-5, 13.5), 0, block=B); r(6, "100k", {1: "RADIO_EN", 2: "GND"}, (-5, 21.5), 0, block=B)
c(7, "22uF", {1: "RADIO_PWR", 2: "GND"}, (-33, -27.7), 0, "1206", "X5R 10 V", B); c(8, "22uF", {1: "RADIO_PWR", 2: "GND"}, (-25, -27.7), 0, "1206", "X5R 10 V", B); c(9, "100nF", {1: "RADIO_PWR", 2: "GND"}, (-18.5, -27.7), 0, block=B)
r(7, "10k", {1: "RADIO_PWR", 2: "RADIO_CS"}, (-17, -9), 0, block=B); r(8, "10k", {1: "RADIO_PWR", 2: "SX1262_CS"}, (-29, -9), 0, block=B)
r(9, "4.7k", {1: "RADIO_PWR", 2: "RADIO_SCL"}, (-23, -9), 0, block=B); r(10, "4.7k", {1: "RADIO_PWR", 2: "RADIO_SDA"}, (-23, -5.5), 0, block=B)
r(11, "100k", {1: "RADIO_RESET", 2: "GND"}, (-29, -5.5), 0, block=B); r(12, "33", {1: "RADIO_SCK", 2: "RADIO_SCK_C"}, (-17, -5.5), 0, block=B)

# ---- 4G ----
B = "4G board on a cable: 5 V switch, key, serial lines"
b.add("Q4", "Transistor_FET:AO3401A", SOT, "AO3401A", {1: "LTE_GATE", 2: "MAIN5_PWR", 3: "LTE_PWR"}, (4, -16.5), 180, "AO3401A", "P-channel MOSFET 30 V", B)
r(13, "100k", {1: "MAIN5_PWR", 2: "LTE_GATE"}, (11.6, -16), 90, block=B); c(10, "100nF", {1: "MAIN5_PWR", 2: "LTE_GATE"}, (8.6, -17.4), 0, block=B)
b.add("Q5", "Transistor_FET:2N7002", SOT, "2N7002", {1: "LTE_EN", 2: "GND", 3: "LTE_DRV"}, (20.5, -12.5), 0, "2N7002", "N-channel MOSFET", B)
r(14, "10k", {1: "LTE_GATE", 2: "LTE_DRV"}, (16.5, -10.5), 0, block=B); r(15, "100k", {1: "LTE_EN", 2: "GND"}, (20.5, -9), 0, block=B)
b.add("C11", "Device:C_Polarized", "Capacitor_THT:CP_Radial_D10.0mm_P5.00mm", "470uF 16V", {1: "LTE_PWR", 2: "GND"}, (-4.7, -12), 180, "470uF 16V, 10 mm wide, 5 mm pins", "Electrolytic capacitor 470 uF 16 V, low ESR, 105 C", B)
b.jst("J4", "XH", 6, "4G BOARD", {1: "LTE_PWR", 2: "GND", 3: "LTE_RXD", 4: "LTE_TXD", 5: "LTE_PWRKEY", 6: "GND"}, (1, -34), 0, {1: "5V", 2: "G", 3: "RXD", 4: "TXD", 5: "KEY", 6: "G"}, B)
r(16, "1k", {1: "LTE_TX", 2: "LTE_RXD"}, (19, -28.5), 0, block=B); r(17, "1k", {1: "LTE_RX", 2: "LTE_TXD"}, (19, -25.5), 0, block=B)
b.add("Q6", "Transistor_FET:2N7002", SOT, "2N7002", {1: "LTE_KEY", 2: "GND", 3: "LTE_PWRKEY"}, (25.5, -27), 0, "2N7002", "N-channel MOSFET", B); r(18, "100k", {1: "LTE_KEY", 2: "GND"}, (31, -25.5), 0, block=B)

# ---- processor ----
B = "Processor"
esp = {i: None for i in range(1, 42)}
esp.update({1: "GND", 40: "GND", 41: "GND", 2: "+3V3", 3: "ESP_EN", 13: "USB_DN", 14: "USB_DP", 27: "BUTTON", 31: "LED", 39: "BATT_SENSE",
            4: "LTE_EN", 5: "RADIO_EN", 6: "RADIO_RESET", 7: "RADIO_SCL", 8: "RADIO_SDA", 9: "RADIO_SCK", 10: "RADIO_MISO", 11: "RADIO_MOSI", 12: "RADIO_CS",
            17: "LTE_TX", 18: "LTE_RX", 19: "LTE_KEY", 20: "SPARE_A", 21: "SPARE_B"})
b.add("U1", "RF_Module:ESP32-S3-WROOM-1", "boodskap:ESP32-S3-WROOM-1_0.3mm", "ESP32-S3-WROOM-1-N16R2", esp, (32, 33), 0, "ESP32-S3-WROOM-1-N16R2", "Processor module, 16 MB flash, 2 MB PSRAM, rated to 85 C", B)
c(12, "22uF", {1: "+3V3", 2: "GND"}, (19, 36), 90, "1206", "X5R 10 V", B); c(13, "100nF", {1: "+3V3", 2: "GND"}, (19, 31), 90, block=B)
r(19, "10k", {1: "+3V3", 2: "ESP_EN"}, (22, 15), 90, block=B); c(14, "1uF", {1: "ESP_EN", 2: "GND"}, (25, 15), 90, block=B)
b.add("SW1", "Switch:SW_Push", "Button_Switch_SMD:SW_SPST_TL3342", "SET-UP", {1: "BUTTON", 2: "GND"}, (43, 8), 0, "TL3342", "Push button 5 x 5 mm", B); r(20, "10k", {1: "+3V3", 2: "BUTTON"}, (43, 14), 0, block=B)
b.add("D3", "Device:LED", "LED_SMD:LED_0805_2012Metric", "green", {1: "GND", 2: "LED_A"}, (43, 1), 0, "LED green 0805", "Light, 0805", B); r(21, "1k", {1: "LED", 2: "LED_A"}, (43, -2.5), 180, block=B)
B = "USB for programming (no power from here)"
usb = {k: None for k in ("A8", "B8")}; usb.update({k: "GND" for k in ("A1", "A12", "B1", "B12", "S1", "SH")}); usb.update({k: "USB_5V" for k in ("A4", "A9", "B4", "B9")})
usb.update({"A5": "USB_CC1", "B5": "USB_CC2", "A6": "USB_DP", "B6": "USB_DP", "A7": "USB_DN", "B7": "USB_DN"})
b.add("J5", "Connector:USB_C_Receptacle_USB2.0_16P", "boodskap:USB_C_edge", "USB-C", usb, (46.6, -14), 90, "TYPE-C-31-M-12", "USB-C socket", B)
r(22, "5.1k", {1: "USB_CC1", 2: "GND"}, (39, -21), 0, block=B); r(23, "5.1k", {1: "USB_CC2", 2: "GND"}, (39, -6.5), 0, block=B)
b.add("U4", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "USB_DP", 2: "GND", 3: "USB_DN", 4: "USB_DN", 5: "USB_5V", 6: "USB_DP"}, (37, -13.8), 90, "USBLC6-2SC6", "Surge protection for USB", B)
B = "Spare plug for later parts"
b.jst("J7", "XH", 4, "SPARE", {1: "+3V3", 2: "GND", 3: "SPARE_A", 4: "SPARE_B"}, (22, -34), 0, {1: "3V3", 2: "G", 3: "12", 4: "13"}, B)
# ---- wide copper for the currents of the battery, the chargers and the 4G board ----
# Laid before the router starts and locked. (net, side, width, points) and (net, points of vias)
b.wide = [("RAW_PWR", "B", 2, [(-41, -34), (-41, -29.5), (-9.1, -29.5), (-5, -25.4), (-5, -22)]),
          ("FUSED_PWR", "B", 2, [(-25, -34), (-25, -37.9), (-12, -37.9), (-3, -37.9), (-1.5, -30), (4.92, -25.4), (4.92, -22)]),
          ("FUSED_PWR", "B", 2, [(-12, -34), (-12, -37.9)]),
          ("FUSED_PWR", "F", 2, [(4.92, -22), (7.5, -20.4), (9.6, -20.4)]),
          ("VIN_PWR", "F", 2, [(12.5, -19.4), (16, -19.6), (21, -20)]),
          ("VIN_PWR", "B", 2, [(18.1, -19.7), (18.1, -15), (13.1, -10), (4, -10), (4, -6), (4, 9)]),
          ("VIN_PWR", "F", 1.5, [(4, -6), (2, -7.3), (-1.5, -7.47)]), ("VIN_PWR", "F", 1.5, [(4, 9), (2, 7.7), (-1.5, 7.53)]),
          ("MAIN5_PWR", "F", 2, [(9.08, -6), (9.08, -12.7), (7, -15)]), ("MAIN5_PWR", "F", 0.6, [(7, -15), (4.94, -15.55)]),
          ("MAIN5_PWR", "F", 1.5, [(9.08, -6), (11.5, -7.3), (15, -7.47)]),
          ("LTE_PWR", "F", 2, [(2.7, -16.5), (0, -16.5), (0, -30), (1, -34)]), ("LTE_PWR", "F", 2, [(0, -16.5), (-4.7, -12)]),
          # the battery measurement, on its own way round the crowded middle
          ("BATT_SENSE", "F", 0.25, [(40.75, 36.99), (43, 36.99)]), ("BATT_SENSE", "B", 0.25, [(43, 36.99), (43, -2), (31.25, -13.75), (31.25, -19.93)]),
          ("BATT_SENSE", "F", 0.25, [(29.5, -19.93), (33, -19.93)])]
b.wide_vias = [("BATT_SENSE", [(43, 36.99), (31.25, -19.93)]), ("VIN_PWR", [(17.6, -19.2), (17.6, -20.2), (18.6, -19.2), (18.6, -20.2)])]

if __name__ == "__main__":
    run(b)
