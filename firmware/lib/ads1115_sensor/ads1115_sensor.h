#pragma once

#include <Arduino.h>
#include <Adafruit_ADS1X15.h>
#include "config.h"

// Thin wrapper around Adafruit's ADS1X15 library, pre-configured with
// this board's address. Gain defaults to +-4.096V, a reasonable
// starting point on a 3.3V system - adjust in begin() if your PT1000
// bias circuit needs a different range.
class Ads1115Sensor {
public:
    bool begin();
    void setGain(adsGain_t gain);
    void setDataRate(uint16_t rate);  // RATE_ADS1115_xxxSPS
    float readVolts(uint8_t channel);  // channel: 0-3, single-ended

private:
    Adafruit_ADS1115 ads_;
};
