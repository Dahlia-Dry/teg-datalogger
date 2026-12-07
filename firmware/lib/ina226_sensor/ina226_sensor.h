#pragma once

#include <Arduino.h>
#include <INA226.h>
#include "config.h"

// Thin wrapper around Rob Tillaart's INA226 library, pre-configured
// with this board's address and shunt resistor.
class Ina226Sensor {
public:
    bool begin();

    float busVoltage_V();
    float shuntVoltage_mV();
    float current_mA();
    float power_mW();

private:
    INA226 ina226_{INA226_I2C_ADDR};
};
