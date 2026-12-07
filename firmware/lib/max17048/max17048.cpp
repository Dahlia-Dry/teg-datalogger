#include "max17048.h"
#include <Wire.h>
#include "config.h"

namespace {
constexpr uint8_t REG_VCELL = 0x02;  // 78.125 uV/LSB
constexpr uint8_t REG_SOC   = 0x04;  // 1/256 %/LSB
}

bool Max17048::begin() {
    Wire.beginTransmission(MAX17048_I2C_ADDR);
    return Wire.endTransmission() == 0;
}

bool Max17048::readReg(uint8_t reg, uint16_t& value) {
    Wire.beginTransmission(MAX17048_I2C_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(MAX17048_I2C_ADDR, (uint8_t)2) != 2) return false;
    value = (Wire.read() << 8) | Wire.read();
    return true;
}

float Max17048::cellVoltage() {
    uint16_t raw;
    return readReg(REG_VCELL, raw) ? raw * 78.125e-6f : NAN;
}

float Max17048::percent() {
    uint16_t raw;
    // can read slightly above 100% when full - clamp for display
    return readReg(REG_SOC, raw) ? min(raw / 256.0f, 100.0f) : NAN;
}
