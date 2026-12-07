#pragma once

#include <Arduino.h>
#include <Wire.h>

// Scans the I2C bus and prints every address that ACKs to the given
// stream (usually Serial). Returns the number of devices found.
uint8_t i2cScan(Stream& out);
