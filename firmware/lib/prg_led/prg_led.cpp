#include "prg_led.h"

void PrgLed::begin() {
    FastLED.addLeds<WS2812B, PIN_PRG_LED, GRB>(leds_, PRG_LED_NUM_PIXELS);
    FastLED.setBrightness(PRG_LED_BRIGHTNESS);
    off();
}

void PrgLed::setColor(uint8_t r, uint8_t g, uint8_t b) {
    leds_[0] = CRGB(r, g, b);
    FastLED.show();
}

void PrgLed::off() {
    FastLED.clear();
    FastLED.show();
}
