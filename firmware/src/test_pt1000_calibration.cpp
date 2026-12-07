// PT1000 two-point calibration -- run with: pio run -e test_pt1000_calibration -t upload
//
// Put BOTH PT1000 probes at the same known temperature (ice bath,
// boiling water, or alongside a reference thermometer), wait for the
// readings to settle, then type in the serial monitor:
//
//   1 <temp_C>   capture point 1, e.g. "1 0.0" in an ice bath
//   2 <temp_C>   capture point 2, e.g. "2 99.6" in boiling water
//   r            clear captured points
//
// Pick the two points as far apart as practical, bracketing the range
// you'll actually log. After both are captured, the program prints the
// gain/offset lines to paste into lib/common/config.h. Readings use
// whatever calibration is currently in config.h, so after pasting and
// reflashing you can check the result live.
#include <Arduino.h>
#include "pins.h"
#include "i2c_bus.h"
#include "config.h"
#include "ads1115_sensor.h"
#include "pt1000.h"

constexpr uint8_t CAPTURE_READINGS = 20;  // ~20 x 8 samples per channel

Ads1115Sensor ads1115;
Pt1000Sensors pt1000;

struct CalPoint {
    bool  captured = false;
    float ref_ohms = 0;     // true PT1000 resistance at the reference temp
    float meas_ohms[2] {};  // uncalibrated measured resistance per sensor
};
CalPoint points[2];

String line;

float calibrated(float ohms, float gain, float offset) { return gain * ohms + offset; }

void capture(uint8_t idx, float ref_c) {
    Serial.printf("Capturing point %u at %.3f C...\n", idx + 1, ref_c);
    float sum1 = 0, sum2 = 0;
    for (uint8_t i = 0; i < CAPTURE_READINGS; i++) {
        float v1, v2;
        pt1000.readVolts(v1, v2);
        if (v1 > PT1000_OPEN_CIRCUIT_V || v2 > PT1000_OPEN_CIRCUIT_V) {
            Serial.println("ERROR: a PT1000 reads open circuit - fix the wiring, then capture again.");
            return;
        }
        sum1 += pt1000ResistanceFromVolts(v1);
        sum2 += pt1000ResistanceFromVolts(v2);
        delay(100);
    }
    CalPoint& p = points[idx];
    p.captured     = true;
    p.ref_ohms     = pt1000ResistanceFromTemp(ref_c);
    p.meas_ohms[0] = sum1 / CAPTURE_READINGS;
    p.meas_ohms[1] = sum2 / CAPTURE_READINGS;
    Serial.printf("Point %u: ref %.3f ohm | PT1000_1 %.3f ohm | PT1000_2 %.3f ohm\n",
                  idx + 1, p.ref_ohms, p.meas_ohms[0], p.meas_ohms[1]);

    if (!points[0].captured || !points[1].captured) return;

    float dref = points[1].ref_ohms - points[0].ref_ohms;
    if (fabsf(dref) < 10.0f) {  // ~2.5C apart
        Serial.println("ERROR: points are too close together - use reference temps further apart.");
        return;
    }
    Serial.println();
    Serial.println("Paste into lib/common/config.h:");
    for (uint8_t s = 0; s < 2; s++) {
        float gain   = dref / (points[1].meas_ohms[s] - points[0].meas_ohms[s]);
        float offset = points[0].ref_ohms - gain * points[0].meas_ohms[s];
        Serial.printf("constexpr float PT1000_%u_CAL_GAIN        = %.6ff;\n", s + 1, gain);
        Serial.printf("constexpr float PT1000_%u_CAL_OFFSET_OHMS = %.4ff;\n", s + 1, offset);
    }
    Serial.println();
}

void handleCommand(const String& cmd) {
    float ref_c;
    if (cmd == "r") {
        points[0] = CalPoint();
        points[1] = CalPoint();
        Serial.println("Calibration points cleared.");
    } else if ((cmd[0] == '1' || cmd[0] == '2') && sscanf(cmd.c_str() + 1, "%f", &ref_c) == 1) {
        capture(cmd[0] - '1', ref_c);
    } else {
        Serial.println("Commands: '1 <temp_C>', '2 <temp_C>', 'r'");
    }
}

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);

    i2cBusBegin();  // also powers the OLED - required, see i2c_bus.h

    Serial.println("Initializing ADS1115...");
    if (!ads1115.begin()) {
        Serial.println("ERROR: ADS1115 not found.");
        while (1) { delay(1000); }
    }
    pt1000.begin(ads1115);
    Serial.println("ADS1115 ready.");
    Serial.println("Commands: '1 <temp_C>', '2 <temp_C>', 'r'");
    Serial.println();
    Serial.println("v1_V,v2_V,r1_ohm,r2_ohm,t1_C,t2_C");
}

void loop() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            line.trim();
            if (line.length()) handleCommand(line);
            line = "";
        } else {
            line += c;
        }
    }

    static uint32_t last_print = 0;
    if (millis() - last_print < 1000) return;
    last_print = millis();

    float v1, v2;
    pt1000.readVolts(v1, v2);
    float r1 = calibrated(pt1000ResistanceFromVolts(v1), PT1000_1_CAL_GAIN, PT1000_1_CAL_OFFSET_OHMS);
    float r2 = calibrated(pt1000ResistanceFromVolts(v2), PT1000_2_CAL_GAIN, PT1000_2_CAL_OFFSET_OHMS);
    Serial.printf("%.5f,%.5f,%.2f,%.2f,%.3f,%.3f\n",
                  v1, v2, r1, r2, pt1000TempFromResistance(r1), pt1000TempFromResistance(r2));

    // A saturated input still produces plausible-looking numbers above
    // (2127 ohm / 301C), so call it out explicitly.
    static uint8_t warn_countdown = 0;
    bool open1 = v1 > PT1000_OPEN_CIRCUIT_V, open2 = v2 > PT1000_OPEN_CIRCUIT_V;
    if ((open1 || open2) && warn_countdown-- == 0) {
        warn_countdown = 9;  // repeat every ~10s
        Serial.printf("WARNING: ADC saturated (open circuit) on%s%s - check probe and connector "
                      "(PT1000_1 = CN4 / AIN0, PT1000_2 = CN5 / AIN1).\n",
                      open1 ? " PT1000_1" : "", open2 ? " PT1000_2" : "");
    }
}
