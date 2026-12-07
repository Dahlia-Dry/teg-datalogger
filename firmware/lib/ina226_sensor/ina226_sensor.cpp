#include "ina226_sensor.h"

bool Ina226Sensor::begin() {
    if (!ina226_.begin()) {
        return false;
    }
    ina226_.setMaxCurrentShunt(INA226_MAX_EXPECTED_AMPS, INA226_SHUNT_OHMS);
    // Default is a single ~1ms conversion, so each read is a snapshot of
    // whatever ripple/hum is on the line. Average 128 x (1.1ms shunt +
    // 1.1ms bus) = ~0.28s per reading instead - ~14 mains cycles at
    // 50Hz, so hum averages out.
    ina226_.setAverage(INA226_128_SAMPLES);
    ina226_.setShuntVoltageConversionTime(INA226_1100_us);
    ina226_.setBusVoltageConversionTime(INA226_1100_us);
    return true;
}

float Ina226Sensor::busVoltage_V()    { return ina226_.getBusVoltage(); }
float Ina226Sensor::shuntVoltage_mV() { return ina226_.getShuntVoltage_mV(); }
float Ina226Sensor::current_mA()      { return ina226_.getCurrent_mA(); }
float Ina226Sensor::power_mW()        { return ina226_.getPower_mW(); }
