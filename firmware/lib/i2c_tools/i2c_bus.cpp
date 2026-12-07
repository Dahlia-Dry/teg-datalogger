#include "i2c_bus.h"
#include "pins.h"

void i2cBusBegin() {
    pinMode(PIN_OLED_PWR, OUTPUT);
    digitalWrite(PIN_OLED_PWR, LOW);
    delay(100);  // OLED datasheet: 100ms for VCC to stabilize
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
}
