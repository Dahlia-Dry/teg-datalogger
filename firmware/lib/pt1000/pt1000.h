#pragma once

#include <Arduino.h>
#include "ads1115_sensor.h"
#include "config.h"

// Reads the two PT1000 sensors through the ADS1115. Each sensor is the
// low side of a divider fed from VCC_3V3 through a 1.3k resistor, with
// the supply switched by Q1 (TMEAS, active low) so excitation is only
// on while measuring.
class Pt1000Sensors {
public:
    // Call after ads.begin(). Sets the ADS1115 to +-2.048V (covers
    // PT1000 readings up to ~300C on this divider) and 860 SPS.
    void begin(Ads1115Sensor& ads);

    // Turns excitation on, averages `samples` readings of each channel,
    // turns it off again.
    void readVolts(float& v1, float& v2, uint8_t samples = 8);

    // readVolts() + calibration from config.h + conversion to Celsius.
    // Returns NAN for a sensor that's unplugged (ADC saturated) or
    // shorted.
    void readCelsius(float& t1, float& t2, uint8_t samples = 8);

private:
    Ads1115Sensor* ads_ = nullptr;
};

// An unplugged/open PT1000 lets the 1.3k pull its input towards 3.3V,
// past the ADS1115's +-2.048V range, so it reads ~2.048V (= ~2127 ohm,
// ~300C on paper). Treat anything above this as "no sensor".
constexpr float PT1000_OPEN_CIRCUIT_V = 2.0f;

// Divider voltage -> PT1000 resistance using the nominal circuit values
// (before calibration).
float pt1000ResistanceFromVolts(float volts);

// IEC 60751 (Callendar-Van Dusen) conversions. Below 0C the C term is
// ignored, which costs <0.02C down to -50C.
float pt1000TempFromResistance(float ohms);
float pt1000ResistanceFromTemp(float celsius);
