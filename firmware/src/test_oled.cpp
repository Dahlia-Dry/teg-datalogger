// OLED (HS13L03W2C01, SH1106) test -- run with: pio run -e test_oled -t upload
//
// Cycles through a few screens every 2s: text, shapes, an all-pixels-on
// check for dead pixels, a contrast sweep and a live counter. If the
// image looks shifted by 2 columns or has noise on one edge, the module
// isn't actually SH1106 - try U8G2_SSD1306_128X64_NONAME_F_HW_I2C in
// lib/oled_display/oled_display.h.
#include <Arduino.h>
#include "pins.h"
#include "i2c_bus.h"
#include "oled_display.h"

OledDisplay oled;

void screenText(U8G2& g) {
    g.setFont(u8g2_font_ncenB10_tr);
    g.drawStr(0, 14, "Alfa-C");
    g.setFont(u8g2_font_6x10_tr);
    g.drawStr(0, 30, "OLED test");
    g.setCursor(0, 44);
    g.printf("I2C addr: 0x%02X", oled.address());
    g.drawStr(0, 58, "SH1106 128x64");
}

void screenShapes(U8G2& g) {
    g.drawFrame(0, 0, 128, 64);  // all four edges should be visible
    g.drawLine(0, 0, 127, 63);
    g.drawLine(0, 63, 127, 0);
    g.drawCircle(32, 32, 20);
    g.drawDisc(96, 32, 12);
}

void screenAllOn(U8G2& g) {
    g.drawBox(0, 0, 128, 64);
}

void screenCounter(U8G2& g) {
    g.setFont(u8g2_font_6x10_tr);
    g.drawStr(0, 10, "Uptime:");
    g.setFont(u8g2_font_logisoso24_tn);
    g.setCursor(0, 44);
    g.print(millis() / 1000);
}

void contrastSweep(U8G2& g) {
    g.clearBuffer();
    g.setFont(u8g2_font_6x10_tr);
    g.drawStr(0, 10, "Contrast sweep");
    g.drawBox(0, 20, 128, 44);
    g.sendBuffer();
    for (int c = 0; c <= 255; c += 5)  { g.setContrast(c); delay(15); }
    for (int c = 255; c >= 0; c -= 5)  { g.setContrast(c); delay(15); }
    g.setContrast(0xCF);  // datasheet init value
}

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);
    Serial.println("OLED test starting.");

    i2cBusBegin();  // also powers the OLED - required, see i2c_bus.h
    if (!oled.begin()) {
        Serial.println("ERROR: OLED not found at 0x3C or 0x3D.");
        while (1) { delay(1000); }
    }
    Serial.printf("OLED ready at 0x%02X.\n", oled.address());
}

void loop() {
    static void (*const screens[])(U8G2&) = {screenText, screenShapes, screenAllOn, screenCounter};
    static const char* const names[] = {"text", "shapes", "all pixels on", "counter"};
    static uint8_t i = 0;

    U8G2& g = oled.gfx();
    Serial.printf("Screen: %s\n", names[i]);
    uint32_t start = millis();
    while (millis() - start < 2000) {  // redraw so the counter updates
        g.clearBuffer();
        screens[i](g);
        g.sendBuffer();
        delay(100);
    }

    if (++i == sizeof(screens) / sizeof(screens[0])) {
        Serial.println("Screen: contrast sweep");
        contrastSweep(g);
        i = 0;
    }
}
