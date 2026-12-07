#pragma once

#include <Arduino.h>

// Minimal driver for the MAX17048 LiPo fuel gauge (U6, I2C 0x36) - just
// the two registers we need, so no extra library dependency.
//
// Hardware note (Rev 0.1): the CELL pin (pin 2) is unconnected on the
// schematic, but it's the gauge's voltage-sense input and should be tied
// to the battery + (VDD, the adjacent pin 3). Until it is, readings may
// be wrong - compare cellVoltage() against a multimeter.
class Max17048 {
public:
    bool begin();         // true if the chip answers on I2C
    float cellVoltage();  // V, NAN on I2C error
    float percent();      // state of charge 0-100%, NAN on I2C error

private:
    bool readReg(uint8_t reg, uint16_t& value);
};
