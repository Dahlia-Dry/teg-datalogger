// I2C bus scanner -- run with: pio run -e test_i2c_scan -t upload
// Rescans continuously and prints every address found, so you can
// watch devices come and go (useful for spotting a flaky connection).
#include <Arduino.h>
#include "pins.h"
#include "i2c_bus.h"
#include "i2c_scanner.h"

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);

    // Expect 0x36 (MAX17048), 0x3C (OLED), 0x40 (INA226), 0x48 (ADS1115).
    i2cBusBegin();
    Serial.println("I2C scanner starting.");
}

void loop() {
    Serial.println("Scanning I2C bus...");
    i2cScan(Serial);
    Serial.println();
    delay(2000);
}
