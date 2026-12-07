// PRG_LED (WS2812B-V6) blink test -- run with: pio run -e test_prgled_blink -t upload
#include <Arduino.h>
#include "prg_led.h"

PrgLed prg_led;

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("PRG_LED blink test starting.");

    prg_led.begin();
}

void loop() {
    prg_led.setColor(0, 0, 255);  // blue
    Serial.println("PRG_LED: ON (blue)");
    delay(500);

    prg_led.off();
    Serial.println("PRG_LED: OFF");
    delay(500);
}
