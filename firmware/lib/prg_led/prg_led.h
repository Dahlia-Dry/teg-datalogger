#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include "pins.h"
#include "config.h"

// Thin wrapper around FastLED for the single PRG_LED (WS2812B-V6) on
// the Alfa-C Datalogger board. Adafruit_NeoPixel had timing issues
// with this specific chip generation on the ESP32-S3 (its >280us
// reset/latch requirement isn't reliably met by Adafruit's RMT
// backend) - FastLED is the one confirmed working on real hardware.
class PrgLed {
public:
    void begin();
    void setColor(uint8_t r, uint8_t g, uint8_t b);
    void off();

private:
    CRGB leds_[PRG_LED_NUM_PIXELS];
};
