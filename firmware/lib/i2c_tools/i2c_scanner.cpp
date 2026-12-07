#include "i2c_scanner.h"

uint8_t i2cScan(Stream& out) {
    uint8_t found = 0;
    for (uint8_t addr = 1; addr < 127; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            out.print("  Found device at 0x");
            if (addr < 16) out.print("0");
            out.println(addr, HEX);
            found++;
        }
    }
    if (found == 0) {
        out.println("  No I2C devices found!");
    }
    return found;
}
