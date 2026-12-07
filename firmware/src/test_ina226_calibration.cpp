// INA226 calibration logger -- run with: pio run -e test_ina226_calibration -t upload
//
// Use with a programmable electronic load in CONSTANT CURRENT mode
// (never CV/CR). Step through several known currents, let each settle
// a couple seconds, and record the printed shunt_mV alongside your
// load's true current. Fit true current vs. shunt_mV with linear
// regression; the slope is this board's actual effective shunt
// resistance - put that into INA226_SHUNT_OHMS in lib/common/config.h
// once you have it.
#include <Arduino.h>
#include "pins.h"
#include "i2c_bus.h"
#include "ina226_sensor.h"

Ina226Sensor ina226;

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);

    i2cBusBegin();  // also powers the OLED - required, see i2c_bus.h

    Serial.println("Initializing INA226...");
    if (!ina226.begin()) {
        Serial.println("ERROR: INA226 not found.");
        while (1) { delay(1000); }
    }
    Serial.println("INA226 ready.");
    Serial.println();
    Serial.println("shunt_mV,bus_V,current_mA,power_mW");
}

void loop() {
    Serial.print(ina226.shuntVoltage_mV(), 4); Serial.print(",");
    Serial.print(ina226.busVoltage_V(), 4);    Serial.print(",");
    Serial.print(ina226.current_mA(), 4);      Serial.print(",");
    Serial.println(ina226.power_mW(), 4);

    delay(500);
}
