/* Pins of the gateway's circuit board (hardware/pcb). ESP32-S3-WROOM-1-N16R2.
 * SPDX-License-Identifier: MIT */
#pragma once

/* Radio card in the mini-PCIe socket */
#define PIN_RADIO_CS 8
#define PIN_RADIO_MOSI 18
#define PIN_RADIO_SCK 16
#define PIN_RADIO_MISO 17
#define PIN_RADIO_RESET 6   /* HIGH = reset */
#define PIN_RADIO_POWER 5  /* HIGH = card on */
#define PIN_RADIO_SDA 15     /* the card's temperature sensor */
#define PIN_RADIO_SCL 7
#define RADIO_SPI_HZ 2000000

/* 4G board */
#define PIN_LTE_TX 9       /* to the 4G board's RXD */
#define PIN_LTE_RX 10       /* from its TXD */
#define PIN_LTE_KEY 11       /* HIGH pulls its PWRKEY to ground */
#define PIN_LTE_POWER 4    /* HIGH = 5 V on */

/* Battery */
#define PIN_BATT_ADC 1      /* ADC1 channel 0, 1 M and 220 k */

/* People */
#define PIN_LED 38          /* HIGH = on */
#define PIN_BUTTON 0        /* LOW = pressed; also the BOOT button */

#define SPARE_PIN_A 12
#define SPARE_PIN_B 13
