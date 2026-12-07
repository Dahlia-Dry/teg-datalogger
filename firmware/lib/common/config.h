#pragma once

// Shared constants: I2C addresses, sensor calibration values, etc.
// Keeping these in one place means every test program and main.cpp
// agree on the same numbers.

#include <Arduino.h>

// --- I2C addresses ---
constexpr uint8_t INA226_I2C_ADDR   = 0x40;  // A0/A1 both tied to GND (confirmed on hardware)
constexpr uint8_t ADS1115_I2C_ADDR  = 0x48;  // ADDR tied to GND (confirmed via I2C scan)
constexpr uint8_t MAX17048_I2C_ADDR = 0x36;  // fixed address, not configurable - for later use
constexpr uint8_t OLED_I2C_ADDR     = 0x3C;  // SH1106 default; 0x3D if the module's
                                             // address jumper is moved (OledDisplay
                                             // probes both)

// --- INA226 current sensor (R15 shunt) ---
constexpr float INA226_SHUNT_OHMS        = 0.5f;   // R15 nominal value - replace with your
                                                     // calibrated effective value once you've
                                                     // run test_ina226_calibration
constexpr float INA226_MAX_EXPECTED_AMPS = 0.15f;   // 0.15A * 0.5ohm = 75mV, within the
                                                     // INA226's +-81.92mV shunt voltage range

// --- Programmable LED ---
constexpr uint8_t PRG_LED_NUM_PIXELS = 1;
constexpr uint8_t PRG_LED_BRIGHTNESS = 20;  // 0-255

// --- PT1000 temperature sensors ---
// Each PT1000 is the low side of a divider fed from VCC_3V3 (switched
// by Q1/TMEAS) through a 1.3k resistor: R20 -> PT1000_1 on AIN0,
// R19 -> PT1000_2 on AIN1.
constexpr uint8_t PT1000_1_ADS_CHANNEL = 0;
constexpr uint8_t PT1000_2_ADS_CHANNEL = 1;
constexpr float   PT1000_SERIES_OHMS   = 1300.0f;  // R19 / R20 nominal
// Actual VCC_3V3, not the nominal 3.3 V: on Rev 0.1 a mis-sized regulator
// resistor leaves the rail at ~3.0 V. The ADC measures absolute volts, so
// this must match the real rail - 1% off (30 mV) is ~6 C. When the rail
// is fixed, set this to the new measured value AND redo the calibration
// below (it was taken at ~3.0 V and will be tens of degrees off).
constexpr float   PT1000_EXCITATION_V  = 3.04f;
constexpr uint8_t PT1000_SETTLE_MS     = 2;        // after enabling excitation

// Two-point calibration, applied in the resistance domain:
//   R_true = GAIN * R_measured + OFFSET_OHMS
// This absorbs series-resistor tolerance, excitation/ADC gain error and
// lead resistance. Run test_pt1000_calibration and paste its output here.
// These values only hold for the PT1000_EXCITATION_V they were derived
// with - changing it without re-deriving them shifts every reading.
// 2026-11: two-point cal at 50 C (1193.971 ohm) and 120 C (1460.680 ohm),
// rail at ~3.0 V. ADC volts at the two points: PT1000_1 1.4523 / 1.5818,
// PT1000_2 1.4514 / 1.5816. Raw readings (at PT1000_EXCITATION_V = 3.04):
// PT1000_1 1189.12 / 1410.16 ohm, PT1000_2 1187.65 / 1409.83 ohm.
constexpr float PT1000_1_CAL_GAIN        = 1.206611f;
constexpr float PT1000_1_CAL_OFFSET_OHMS = -240.8307f;
constexpr float PT1000_2_CAL_GAIN        = 1.200432f;
constexpr float PT1000_2_CAL_OFFSET_OHMS = -231.7261f;

// --- Main firmware ---
// Sensor read / display refresh / SD log period - one interval for all
// three. Change it here, or at runtime with the "interval <ms>" serial
// command.
constexpr uint32_t UPDATE_INTERVAL_MS_DEFAULT = 1000;
constexpr uint32_t UPDATE_INTERVAL_MS_MIN     = 250;   // one full update takes ~50-100ms
// SW1 selects the mode: live (display only) or record (log to SD).
constexpr bool     SWITCH_LOW_MEANS_LIVE      = true;  // flip if SW1 feels backwards
// OLED while recording (live mode always shows it):
//   Off       - blanked, to save ~7 mA (roughly half the record-mode drain)
//   On        - keeps showing readings, with a "REC" / "NO SD" tag on top
//   OnUsbOnly - on while plugged into a computer (power doesn't matter
//               then), blanked on battery. Follows USB being plugged in or
//               out mid-recording. A plain USB wall charger counts as
//               battery - see usbPlugged() in main.cpp.
enum class OledWhileRecording { Off, On, OnUsbOnly };
constexpr OledWhileRecording OLED_WHILE_RECORDING = OledWhileRecording::OnUsbOnly;
constexpr uint8_t  SWITCH_DEBOUNCE_MS         = 30;

// --- Power ---
// See README "Power consumption" for the current budget.
constexpr uint32_t CPU_FREQ_MHZ = 80;  // 240 default; 80 is plenty and saves ~15-20mA.
                                       // Don't go lower - USB and the 20MHz SD SPI clock
                                       // need the 80MHz APB.
// Light-sleep between updates when NOT plugged into a computer (USB stops
// in light sleep, so on USB the firmware stays awake - it's USB-powered
// then anyway). Wakes on the update timer or immediately on a SW1 flip.
constexpr bool     LIGHT_SLEEP_ON_BATTERY = true;
constexpr uint32_t LIGHT_SLEEP_AFTER_BOOT_MS = 5000;  // stay awake so USB can enumerate
// While light-sleeping, USB is off, so a computer plugged in later can't
// enumerate the board and the firmware never notices it (no reset either -
// the battery keeps it running). Stay awake for USB_PROBE_WINDOW_MS every
// USB_PROBE_PERIOD_MS so the host gets a chance; once it does, the
// firmware stays awake as on USB. Worst-case reconnect delay = the period.
// Cost: roughly window/period of awake current, ~1 mA at these values.
constexpr uint32_t USB_PROBE_PERIOD_MS = 30000;
constexpr uint32_t USB_PROBE_WINDOW_MS = 2000;
// PRG_LED only lights while a reading is being taken (~50-100ms per
// interval) instead of staying on - saves ~2-3mA. false = solid status
// colour as before.
constexpr bool     LED_FLASH_ON_UPDATE = true;

// --- SD card logging ---
constexpr uint32_t SD_SPI_FREQ_HZ         = 20000000;
constexpr uint16_t SD_FLUSH_EVERY_N_ROWS  = 1;     // 1 = flush every row: at most one
                                                   // row lost on power loss/card pull
constexpr uint32_t SD_RETRY_INTERVAL_MS   = 5000;  // retry a missing/failed card this often
// Card-detect (CD, IO41): the socket's switch has no external pull-up, so
// firmware uses INPUT_PULLUP. Polarity isn't marked on the schematic -
// the startup log prints the CD state; if it says "no card" with a card
// in, flip SD_CD_LOW_MEANS_INSERTED. Set SD_CARD_DETECT_ENABLED = false
// to ignore CD entirely (mount failures are still caught).
constexpr bool     SD_CARD_DETECT_ENABLED   = true;
constexpr bool     SD_CD_LOW_MEANS_INSERTED = true;
