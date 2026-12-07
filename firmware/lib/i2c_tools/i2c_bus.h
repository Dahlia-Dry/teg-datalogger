#pragma once

#include <Arduino.h>
#include <Wire.h>

// Powers the OLED, then starts the I2C bus on this board's pins. Use
// this instead of Wire.begin() in every program: the OLED shares the
// bus and, left unpowered, is back-fed through SDA/SCL and corrupts it
// (ghost ACKs at most addresses, ESP_ERR_INVALID_STATE on every
// transfer) - even in programs that never draw anything.
void i2cBusBegin();
