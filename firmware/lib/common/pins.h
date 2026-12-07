#pragma once

// Pin assignments for the Alfa-C Datalogger board (TEGnology), read
// directly off teg-datalogger.kicad_sch (Rev 0.1). These came from a
// rendered/zoomed read of the schematic during bring-up, not the
// source file directly - double check against your own schematic if
// anything seems off.

#include <Arduino.h>

// --- I2C bus (shared by INA226, ADS1115, MAX17048 fuel gauge, OLED) ---
constexpr uint8_t PIN_I2C_SDA = 8;
constexpr uint8_t PIN_I2C_SCL = 9;

// --- Programmable LED (WS2812B-V6 NeoPixel, "PRGLED" net) ---
constexpr uint8_t PIN_PRG_LED = 16;

// --- OLED power switch ("OLED" net -> Q2 AO3401A P-MOSFET gate) ---
// Active LOW: drive low to power the OLED's VCC. R21 pulls the gate up,
// so the display is unpowered (and absent from I2C scans) until this
// pin is driven low.
constexpr uint8_t PIN_OLED_PWR = 1;

// --- Buttons ---
constexpr uint8_t PIN_BOOT_BTN = 0;   // "GPIO0" net, S2
// Reset button (S1, "CHIP_PU" net) goes straight to EN, not a regular
// GPIO - nothing to define here.

// --- microSD card (SPI) ---
constexpr uint8_t PIN_SD_CS   = 10;
constexpr uint8_t PIN_SD_MOSI = 11;
constexpr uint8_t PIN_SD_SCK  = 12;
constexpr uint8_t PIN_SD_MISO = 13;
constexpr uint8_t PIN_SD_CD   = 41;  // card detect

// --- Misc ---
// Datalogging mode switch (SW1, SPDT): one position ties IO14 to GND,
// the other leaves it floating - needs INPUT_PULLUP. (Was 15 here
// before; the schematic routes the SWITCH net to IO14, module pin 22.)
constexpr uint8_t PIN_SWITCH = 14;
// PT1000 excitation switch ("TMEAS" net -> Q1 AO3401A P-MOSFET gate).
// Active LOW: drive low to put 3.3V on the R19/R20 dividers. Keep it
// off between readings - continuous excitation self-heats each PT1000
// by ~2mW.
constexpr uint8_t PIN_TMEAS  = 42;
