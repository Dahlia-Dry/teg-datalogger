#include "pt1000.h"
#include "pins.h"

namespace {
constexpr float R0 = 1000.0f;
constexpr float A  = 3.9083e-3f;
constexpr float B  = -5.775e-7f;
}

void Pt1000Sensors::begin(Ads1115Sensor& ads) {
    ads_ = &ads;
    ads_->setGain(GAIN_TWO);  // +-2.048V
    // 860 SPS: 16 conversions take ~25ms instead of ~150ms at the default
    // 128 SPS, so excitation (2 x 2.9mA) and the CPU are on ~6x less.
    // Slightly noisier per sample, but the 8-sample average keeps it
    // around 0.02-0.03C.
    ads_->setDataRate(RATE_ADS1115_860SPS);
    pinMode(PIN_TMEAS, OUTPUT);
    digitalWrite(PIN_TMEAS, HIGH);  // excitation off
}

void Pt1000Sensors::readVolts(float& v1, float& v2, uint8_t samples) {
    digitalWrite(PIN_TMEAS, LOW);
    delay(PT1000_SETTLE_MS);

    float sum1 = 0, sum2 = 0;
    for (uint8_t i = 0; i < samples; i++) {
        sum1 += ads_->readVolts(PT1000_1_ADS_CHANNEL);
        sum2 += ads_->readVolts(PT1000_2_ADS_CHANNEL);
    }

    digitalWrite(PIN_TMEAS, HIGH);
    v1 = sum1 / samples;
    v2 = sum2 / samples;
}

static float toCelsius(float volts, float gain, float offset) {
    // Open circuit saturates the ADC (see PT1000_OPEN_CIRCUIT_V); a short
    // reads ~0 ohm (~-250C). Anything outside ~-125C..300C is a wiring
    // fault, not a temperature.
    if (volts > PT1000_OPEN_CIRCUIT_V) return NAN;
    float ohms = gain * pt1000ResistanceFromVolts(volts) + offset;
    if (ohms < 500.0f) return NAN;
    return pt1000TempFromResistance(ohms);
}

void Pt1000Sensors::readCelsius(float& t1, float& t2, uint8_t samples) {
    float v1, v2;
    readVolts(v1, v2, samples);
    t1 = toCelsius(v1, PT1000_1_CAL_GAIN, PT1000_1_CAL_OFFSET_OHMS);
    t2 = toCelsius(v2, PT1000_2_CAL_GAIN, PT1000_2_CAL_OFFSET_OHMS);
}

float pt1000ResistanceFromVolts(float volts) {
    // V = Vexc * R / (R + Rs)  ->  R = Rs * V / (Vexc - V)
    return PT1000_SERIES_OHMS * volts / (PT1000_EXCITATION_V - volts);
}

float pt1000TempFromResistance(float ohms) {
    // Solve R = R0 * (1 + A*T + B*T^2) for T
    return (-A + sqrtf(A * A - 4.0f * B * (1.0f - ohms / R0))) / (2.0f * B);
}

float pt1000ResistanceFromTemp(float celsius) {
    return R0 * (1.0f + A * celsius + B * celsius * celsius);
}
