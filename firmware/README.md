# Alfa-C Datalogger Firmware

PlatformIO project for TEGnology's Alfa-C Datalogger board
(ESP32-S3-WROOM-1-N8).

## Structure

- `platformio.ini` - one base environment (`esp32-s3-wroom1`) plus one
  environment per test program, each built with `extends` and a
  `build_src_filter` that compiles only its own `src/*.cpp`. Same pattern as the eink-reader-firmware project.
  Uses the built-in `esp32-s3-devkitc-1` board (the PlatformIO
  equivalent of the Arduino IDE's "ESP32S3 Dev Module": 8MB flash /
  no PSRAM, matching the WROOM-1 N8). `ARDUINO_USB_CDC_ON_BOOT=1` is
  set in `build_flags` because this board has no separate USB-UART
  bridge, so it's required for Serial to work at all.
- `lib/` - one folder per IC/peripheral, each a self-contained module
  (PlatformIO auto-discovers anything under `lib/`):
  - `common/` - shared pin definitions (`pins.h`) and constants
    (`config.h`: I2C addresses, calibration values)
  - `prg_led/` - WS2812B-V6 NeoPixel driver (FastLED-based)
  - `ina226_sensor/` - current/power sensor wrapper
  - `ads1115_sensor/` - 4-channel ADC wrapper
  - `pt1000/` - PT1000 excitation switching (TMEAS) plus
    voltage -> resistance -> temperature conversion
  - `oled_display/` - SH1106 OLED wrapper (U8g2), handles the OLED
    power switch and address detection
  - `max17048/` - minimal LiPo fuel gauge driver (cell voltage + %)
  - `sd_logger/` - CSV logging to the microSD card, one new
    `/log_NNNN.csv` per recording session
  - `i2c_tools/` - shared I2C bus scanner, used by the scan test and
    by `main.cpp`'s startup diagnostics
- `src/` - `main.cpp` (real firmware) plus one file per test program.
  Exactly one is active per environment.

## Main firmware behaviour

SW1 selects the mode:

- **Live**: readings shown on the OLED.
- **Record**: a new `/log_NNNN.csv` is created on the SD card and every
  reading is appended to it, until SW1 is flipped back. The OLED is set
  by `OLED_WHILE_RECORDING` in `lib/common/config.h`: by default
  (`OnUsbOnly`) it keeps showing readings with "REC" (or "NO SD") at the
  top while plugged into a computer, and is blanked on battery to save
  ~7 mA. `On` / `Off` keep it on / blank it regardless.

Readings are taken every `UPDATE_INTERVAL_MS_DEFAULT` (5 s) in
`lib/common/config.h` - the same interval drives the display and the
log. It can also be changed at runtime with the serial command
`interval <ms>`. Every reading is printed to Serial as CSV in both modes.

The OLED's top-right corner shows "USB" while plugged into a computer,
otherwise a battery icon + % (with the cell voltage top-left). The board
can't sense whether a battery is present - USB 5V feeds LIPO_+ through
the charger, so "no battery" and "full battery on charge" look the same
to the gauge - hence "USB" rather than a battery reading on USB. A USB
wall charger (no data host) shows the battery reading.

PRG_LED: green = live, all sensors found; blue = recording; red = a
sensor is missing (live) or the SD card is missing/failed (record -
retried every 5 s, so inserting a card starts logging). It flashes once
per reading rather than staying on (`LED_FLASH_ON_UPDATE`).

There's no RTC, so the `millis` column is time since boot.

## Power consumption

Estimates from datasheet figures, not measurements - measure the real
number by powering the board from a bench supply at 3.7 V (in place of
the LiPo) and reading its current. All figures are battery current at
3.7 V, 1 s update interval, assuming ~85% regulator efficiency.

| Load | Before optimizing | Now, record mode on battery |
|---|---|---|
| ESP32-S3 | ~45 mA (240 MHz, busy loop) | ~2 mA (80 MHz, awake ~60 ms/s, light sleep ~0.25 mA otherwise) |
| OLED | ~7 mA live / ~0 record | ~0 (sleeping) - ~7 mA in live mode, or recording on USB (`OLED_WHILE_RECORDING`) |
| PRG_LED (WS2812B) | ~2-3 mA lit + ~0.7 mA idle | ~0.7 mA idle (flashes only during readings) |
| PT1000 excitation | ~0.4 mA (150 ms/s) | ~0.07 mA (25 ms/s) |
| SD card | ~0.5-1.5 mA idle + writes | same - depends heavily on the card |
| PWR LED D6 (2.2 k) | ~0.6 mA | same (hardware) |
| R21 (OLED switch gate pull-up, gate held low) | ~0.3 mA | same (hardware) |
| INA226 (continuous) | ~0.3 mA | same |
| MAX17048, ADS1115, regulator Iq | <0.05 mA | same |
| **Total, record mode** | **~50 mA** | **~4-6 mA** |
| **Total, live mode** | **~60 mA** | **~12-14 mA** |

Runtime = battery mAh / total mA, e.g. a 1000 mAh LiPo: ~20 h before,
~7-10 days recording now. On USB the firmware stays awake (light sleep
stops USB), so the "before" figures apply there - fine, it's USB-powered.

Because light sleep stops USB, a computer plugged in while the board is
running on battery can't enumerate it, and the board can't tell USB is
there - it would look dead until reset. To avoid that, on battery the
firmware stays awake for 2 s every 30 s (`USB_PROBE_WINDOW_MS` /
`USB_PROBE_PERIOD_MS` in `config.h`, ~1 mA extra), so plugging in can
take up to ~30 s for the serial port to appear.

Remaining ~2-3 mA floor is mostly hardware - for a future rev:
- PWR LED D6: remove it, or raise R22 to ~47 k (still visible): -0.6 mA.
- R21 (and R18): 10 k -> 100 k: -0.3 mA. The gate only needs a weak pull-up.
- WS2812B idles at ~0.7 mA even when dark: power it through a switch,
  or use a plain LED on a GPIO.
- SD card: a load switch (like the OLED's) so it's only powered while
  writing; meanwhile, pick a card with low idle current.

Further firmware savings, if needed: longer update interval (current
scales almost linearly), `SD_FLUSH_EVERY_N_ROWS` > 1 (fewer FAT
updates, at the cost of losing up to N rows on power loss), INA226 in
triggered mode (-0.3 mA), lower OLED contrast in live mode.

## Usage

Flash the real firmware:

    pio run -e esp32-s3-wroom1 -t upload

Flash a test program instead:

    pio run -e test_prgled_blink -t upload
    pio run -e test_i2c_scan -t upload
    pio run -e test_ina226_calibration -t upload
    pio run -e test_pt1000_calibration -t upload
    pio run -e test_oled -t upload

Then watch output with:

    pio device monitor -e <same env name>

If the port keeps dropping during upload, hold BOOT, plug in USB while
still holding it, then start the upload and release BOOT once it
starts connecting - same manual-bootloader procedure needed in Arduino
IDE, since this board has no auto-reset circuit on native USB.

## Adding a new test or IC module

1. Add a new `lib/<name>/` folder with a small wrapper class, following
   the existing modules as a template.
2. Add a new `src/test_<name>.cpp` with its own `setup()`/`loop()`.
   If it uses I2C, start the bus with `i2cBusBegin()` (from
   `i2c_tools/i2c_bus.h`), not `Wire.begin()` - see the OLED note below.
3. Add a matching `[env:test_<name>]` section to `platformio.ini`
   (copy an existing one, point `build_src_filter` at the new file and
   list only the libraries it needs in `lib_deps`).

## Confirmed hardware notes (from bring-up)

- INA226: address `0x40` (A0/A1 both to GND, confirmed on hardware).
  Shunt R15 is nominally 0.5 ohm - see `test_ina226_calibration` for
  getting the real effective value with a programmable load (use its
  constant-current mode, never CV/CR, and set conservative OCP/OPP
  limits before connecting).
- ADS1115: address `0x48`. PT1000_1 is on AIN0 (via R20) and PT1000_2
  on AIN1 (via R19): each is the low side of a 1.3k divider from
  VCC_3V3, switched by Q1 on TMEAS (GPIO42, active low). AIN2/AIN3 are
  tied to GND. `test_pt1000_calibration` does a two-point calibration
  against known temperatures and prints gain/offset values for
  `config.h`.
- OLED (HS13L03W2C01, 1.3" 128x64): the controller is SH1106, even
  though the datasheet's appendix mentions SSD1306. VCC is switched by
  Q2 on GPIO1 (active low). **Keep it powered whenever the I2C bus is
  in use** - unpowered, it's back-fed through SDA/SCL from the 4.7k
  pull-ups and corrupts the whole bus (ghost ACKs at most addresses,
  `ESP_ERR_INVALID_STATE` on every transfer). `i2cBusBegin()` powers it before
  starting the bus and blanks it with display sleep instead of cutting
  power. Hardware fix for a future rev: put the OLED on the always-on
  rail, or add an I2C isolator/switch in front of it.
- MAX17048 fuel gauge: fixed address `0x36`, VDD on LIPO_+. **Its CELL
  pin (pin 2) is unconnected on the Rev 0.1 schematic** - CELL is the
  gauge's voltage-sense input and should go to battery + (bridge it to
  VDD, the adjacent pin 3). Until then, check the displayed voltage
  against a multimeter before trusting the %.
- No battery-present or USB-power sensing reaches the ESP32 (charger
  /PG unconnected, /CHG only drives the LED). For a future rev, routing
  /PG (or a divider from VCC_5V) to a spare GPIO would let firmware show
  charging / no-battery state properly.
- SW1 (datalogging mode switch) is on IO14, not 15 as first noted -
  checked against the schematic. It's SPDT to GND with no external
  pull-up, so firmware uses INPUT_PULLUP. In `main.cpp` it selects
  live / record mode (`SWITCH_LOW_MEANS_LIVE` in `config.h` flips the sense).
- microSD: SPI on IO10 (CS) / IO11 (MOSI) / IO12 (SCK) / IO13 (MISO),
  card-detect on IO41 with no external pull-up. CD polarity isn't
  marked on the schematic - the startup log prints the CD state; if it
  says "no card" with a card inserted, flip `SD_CD_LOW_MEANS_INSERTED`
  in `config.h`.
- PRG_LED must use FastLED, not Adafruit_NeoPixel - the WS2812B-V6's
  longer reset/latch timing (>280us) isn't reliably handled by
  Adafruit_NeoPixel's ESP32 RMT backend.
