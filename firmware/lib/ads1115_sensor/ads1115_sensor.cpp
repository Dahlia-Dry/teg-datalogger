#include "ads1115_sensor.h"

bool Ads1115Sensor::begin() {
    if (!ads_.begin(ADS1115_I2C_ADDR)) {
        return false;
    }
    ads_.setGain(GAIN_ONE);  // +-4.096V
    return true;
}

void Ads1115Sensor::setGain(adsGain_t gain) {
    ads_.setGain(gain);
}

void Ads1115Sensor::setDataRate(uint16_t rate) {
    ads_.setDataRate(rate);
}

float Ads1115Sensor::readVolts(uint8_t channel) {
    int16_t raw = ads_.readADC_SingleEnded(channel);
    return ads_.computeVolts(raw);
}
