#pragma once

#include <Arduino.h>
#include <U8g2lib.h>
#include "pins.h"

// HS13L03W2C01 1.3" 128x64 OLED. The datasheet's appendix mentions
// SSD1306, but its init sequence (0xAD/0x8B charge pump, 2-column
// offset) is SH1106 - an SSD1306 driver shows a shifted/garbled image.
// VCC is switched by Q2 (PIN_OLED_PWR, active low).
//
// Keep the module powered whenever the I2C bus is in use: unpowered, it
// gets back-fed through SDA/SCL from the bus pull-ups and corrupts the
// whole bus (ghost ACKs at most addresses, ESP_ERR_INVALID_STATE). To
// blank the screen, use setDisplayOn(false) - sleep draws only uA.
class OledDisplay {
public:
    // Switches VCC on and waits for it to stabilize. i2cBusBegin()
    // already does this before starting the bus.
    void powerOn();

    // Powers the module (if not already), finds it at 0x3C or 0x3D and
    // initializes it. Call after Wire.begin(). Returns false if nothing
    // answers.
    bool begin();

    void setDisplayOn(bool on);  // sleep/wake, module stays powered

    // Cuts VCC. Only safe if nothing else will use the I2C bus
    // afterwards (see above).
    void powerOff();

    uint8_t address() const { return addr_; }
    U8G2& gfx() { return u8g2_; }

private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2_{U8G2_R0, U8X8_PIN_NONE, PIN_I2C_SCL, PIN_I2C_SDA};
    uint8_t addr_ = 0;
    bool powered_ = false;
};
