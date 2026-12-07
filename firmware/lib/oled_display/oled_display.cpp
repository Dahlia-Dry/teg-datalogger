#include "oled_display.h"
#include <Wire.h>
#include "config.h"

static bool i2cPresent(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

void OledDisplay::powerOn() {
    if (powered_) return;
    pinMode(PIN_OLED_PWR, OUTPUT);
    digitalWrite(PIN_OLED_PWR, LOW);
    delay(100);  // datasheet: 100ms for VCC to stabilize
    powered_ = true;
}

bool OledDisplay::begin() {
    powerOn();

    if (i2cPresent(OLED_I2C_ADDR)) {
        addr_ = OLED_I2C_ADDR;
    } else if (i2cPresent(0x3D)) {
        addr_ = 0x3D;
    } else {
        return false;
    }

    u8g2_.setI2CAddress(addr_ << 1);  // U8g2 takes the 8-bit address
    u8g2_.begin();
    return true;
}

void OledDisplay::setDisplayOn(bool on) {
    u8g2_.setPowerSave(on ? 0 : 1);  // 0xAF / 0xAE
}

void OledDisplay::powerOff() {
    u8g2_.setPowerSave(1);  // display off (0xAE) before cutting VCC
    delay(100);
    digitalWrite(PIN_OLED_PWR, HIGH);
    powered_ = false;
}
