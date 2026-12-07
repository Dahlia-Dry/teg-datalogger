// Alfa-C Datalogger - main firmware
//
// Every update interval (UPDATE_INTERVAL_MS_DEFAULT in config.h, 1s by
// default) reads both PT1000 temperatures and the INA226 and prints a
// CSV line to Serial. SW1 picks what else happens with each reading:
//
//   Live mode:   values shown on the OLED.
//   Record mode: a new /log_NNNN.csv is created on the SD card and
//                every reading is appended to it. Whether the OLED stays
//                on is set by OLED_WHILE_RECORDING (by default: on USB
//                only, blanked on battery).
//
// The OLED's top-right corner shows "USB" while plugged into a computer
// (the board can't sense whether a battery is present - see
// drawBatteryStatus()), otherwise the battery % from the MAX17048.
//
// PRG_LED: green = live, all sensors found; blue = recording;
//          red = a sensor is missing (live) or the SD card is missing /
//          failed (record - retried every SD_RETRY_INTERVAL_MS).
//          With LED_FLASH_ON_UPDATE it only flashes during each reading.
//
// Power: CPU at CPU_FREQ_MHZ, and on battery the chip light-sleeps
// between updates (LIGHT_SLEEP_ON_BATTERY) - see config.h / README.
//
// Serial commands (newline-terminated):
//   interval <ms>   change the update interval at runtime
#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "pins.h"
#include "config.h"
#include "prg_led.h"
#include "ina226_sensor.h"
#include "ads1115_sensor.h"
#include "pt1000.h"
#include "oled_display.h"
#include "i2c_bus.h"
#include "i2c_scanner.h"
#include "sd_logger.h"
#include "max17048.h"

struct Reading {
    uint32_t millis;
    float t1_C, t2_C;  // NAN if a sensor is unplugged/shorted or the ADS1115 is missing
    float bus_V, current_mA, power_mW;  // NAN if the INA226 is missing
    float batt_pct, batt_V;             // NAN if the MAX17048 is missing (display only, not logged)
};

PrgLed prg_led;
Ina226Sensor ina226;
Ads1115Sensor ads1115;
Pt1000Sensors pt1000;
OledDisplay oled;
SdLogger sd_logger;
Max17048 fuel_gauge;

enum class Mode { Live, Record };
Mode mode = Mode::Live;
uint32_t last_sd_attempt = 0;

bool ina226_ok = false;
bool ads1115_ok = false;
bool oled_ok = false;  // found at startup
bool fuel_gauge_ok = false;

uint32_t update_interval_ms = UPDATE_INTERVAL_MS_DEFAULT;
Reading last_reading;

// --- Update interval ---

void setUpdateInterval(uint32_t ms) {
    update_interval_ms = max(ms, UPDATE_INTERVAL_MS_MIN);
    Serial.printf("Update interval: %lu ms\n", (unsigned long)update_interval_ms);
}

// --- Sensors ---

Reading readSensors() {
    Reading r;
    r.millis = millis();
    r.t1_C = r.t2_C = NAN;
    r.bus_V = r.current_mA = r.power_mW = NAN;
    r.batt_pct = r.batt_V = NAN;

    if (ads1115_ok) {
        pt1000.readCelsius(r.t1_C, r.t2_C);
    }
    if (ina226_ok) {
        r.bus_V      = ina226.busVoltage_V();
        r.current_mA = ina226.current_mA();
        r.power_mW   = ina226.power_mW();
    }
    if (fuel_gauge_ok) {
        r.batt_pct = fuel_gauge.percent();
        r.batt_V   = fuel_gauge.cellVoltage();
    }
    return r;
}

// --- Output ---

// Same columns on Serial and on the SD card
const char* const CSV_HEADER = "millis,t1_C,t2_C,bus_V,current_mA,power_mW";

void formatReading(char* buf, size_t len, const Reading& r) {
    // NAN prints as "nan", which spreadsheet/pandas imports read as missing
    snprintf(buf, len, "%lu,%.3f,%.3f,%.4f,%.4f,%.4f", (unsigned long)r.millis,
             r.t1_C, r.t2_C, r.bus_V, r.current_mA, r.power_mW);
}

void drawValue(U8G2& g, int y, const char* label, float value, const char* fmt, const char* unit) {
    g.drawStr(0, y, label);
    char buf[16];
    if (isnan(value)) {
        snprintf(buf, sizeof(buf), "--");
    } else {
        snprintf(buf, sizeof(buf), fmt, value);
    }
    // right-align the number so digits don't jump around as values change
    int unit_w = g.getStrWidth(unit);
    g.drawStr(128 - unit_w - 2 - g.getStrWidth(buf), y, buf);
    g.drawStr(128 - unit_w, y, unit);
}

bool usbPlugged() {
    // isPlugged() watches USB start-of-frame packets from a host, so it's
    // true when connected to a computer (terminal open or not) and false
    // on battery or a plain USB charger. It can flap false for a few ms,
    // so hold "plugged" for a second after the last true reading.
    static uint32_t last_seen = 0;
    static bool seen = false;
    if (Serial.isPlugged()) {
        last_seen = millis();
        seen = true;
    }
    return seen && millis() - last_seen < 1000;
}

// Top-right corner: "USB" when plugged into a computer, otherwise a
// battery icon + percentage. The board can't tell "no battery" from
// "full battery on charge" (USB 5V feeds LIPO_+ through the charger, and
// the charger's status pins don't reach the ESP32), so while on USB the
// gauge reading is meaningless and we show "USB" instead.
void drawBatteryStatus(U8G2& g, const Reading& r) {
    g.setFont(u8g2_font_5x7_tr);
    if (usbPlugged()) {
        g.drawStr(128 - g.getStrWidth("USB"), 6, "USB");
        return;
    }

    char buf[8];
    if (isnan(r.batt_pct)) {
        snprintf(buf, sizeof(buf), "--");
    } else {
        snprintf(buf, sizeof(buf), "%.0f%%", r.batt_pct);
    }
    int text_x = 128 - g.getStrWidth(buf);
    g.drawStr(text_x, 6, buf);

    // 11x6 battery outline + 1px nub, filled in proportion to charge
    int x = text_x - 15;
    g.drawFrame(x, 0, 11, 6);
    g.drawBox(x + 11, 2, 1, 2);
    if (!isnan(r.batt_pct)) {
        g.drawBox(x + 1, 1, (int)(9 * r.batt_pct / 100.0f + 0.5f), 4);
    }

    // Voltage on the left so it can be checked against a multimeter
    // while the MAX17048's CELL pin question is open (see max17048.h).
    if (!isnan(r.batt_V)) {
        snprintf(buf, sizeof(buf), "%.2fV", r.batt_V);
        g.drawStr(0, 6, buf);
    }
}

// Top-centre recording tag, only drawn in record mode
void drawRecordStatus(U8G2& g) {
    if (mode != Mode::Record) return;
    g.setFont(u8g2_font_5x7_tr);
    const char* tag = sd_logger.active() ? "REC" : "NO SD";
    g.drawStr(64 - g.getStrWidth(tag) / 2, 6, tag);
}

void drawReading(const Reading& r) {
    U8G2& g = oled.gfx();
    g.clearBuffer();

    drawBatteryStatus(g, r);
    drawRecordStatus(g);

    g.setFont(u8g2_font_7x13B_tr);
    drawValue(g, 19, "T1", r.t1_C, "%.2f", "C");
    drawValue(g, 32, "T2", r.t2_C, "%.2f", "C");
    g.drawHLine(0, 35, 128);

    g.setFont(u8g2_font_6x10_tr);
    drawValue(g, 45, "Bus", r.bus_V, "%.3f", "V");
    drawValue(g, 54, "Current", r.current_mA, "%.2f", "mA");
    drawValue(g, 63, "Power", r.power_mW, "%.1f", "mW");

    g.sendBuffer();
}

// --- Status LED ---

uint32_t statusColor() {
    if (mode == Mode::Record) {
        return sd_logger.active() ? 0x0000FF : 0xFF0000;
    }
    return (ina226_ok && ads1115_ok && oled_ok) ? 0x00FF00 : 0xFF0000;
}

void showLed(bool on) {
    uint32_t color = on ? statusColor() : 0;
    static uint32_t shown = 0xFFFFFFFF;
    if (color == shown) return;
    shown = color;
    prg_led.setColor(color >> 16, (color >> 8) & 0xFF, color & 0xFF);
}

// Solid status colour, or off between readings when flashing
void updateLed() { showLed(!LED_FLASH_ON_UPDATE); }

// --- SD recording ---

void startRecording() {
    last_sd_attempt = millis();
    if (sd_logger.start(CSV_HEADER)) {
        Serial.printf("Recording to %s\n", sd_logger.path());
    } else {
        Serial.printf("ERROR: SD card %s - retrying every %lu s.\n",
                      SdLogger::cardPresent() ? "failed to mount / create file" : "not inserted",
                      (unsigned long)(SD_RETRY_INTERVAL_MS / 1000));
    }
}

void recordReading(const char* line) {
    if (sd_logger.active()) {
        if (!sd_logger.writeLine(line)) {
            Serial.println("ERROR: SD write failed (card removed or full?) - recording stopped.");
            last_sd_attempt = millis();
        }
    } else if (millis() - last_sd_attempt >= SD_RETRY_INTERVAL_MS) {
        startRecording();  // starts a new file; this reading goes into it below
        if (sd_logger.active()) sd_logger.writeLine(line);
    }
}

// --- Mode / switch ---

bool oledShowsReadings() {
    if (mode == Mode::Live) return true;
    switch (OLED_WHILE_RECORDING) {
        case OledWhileRecording::On:        return true;
        case OledWhileRecording::OnUsbOnly: return usbPlugged();
        default:                            return false;
    }
}

// Redraws the OLED, and wakes or blanks it to match oledShowsReadings()
void updateOled() {
    if (!oled_ok) return;
    static bool on = false;  // setup() starts it blanked
    bool want = oledShowsReadings();
    if (want) drawReading(last_reading);  // fill the buffer before waking
    if (want != on) {
        oled.setDisplayOn(want);
        on = want;
    }
}

void setMode(Mode m) {
    mode = m;
    if (m == Mode::Live) {
        if (sd_logger.active()) Serial.printf("Closed %s\n", sd_logger.path());
        sd_logger.stop();
        Serial.println("Live mode.");
    } else {
        Serial.println("Record mode.");
        startRecording();
    }
    updateOled();
    updateLed();
}

Mode switchMode() {
    bool live = (digitalRead(PIN_SWITCH) == LOW) == SWITCH_LOW_MEANS_LIVE;
    return live ? Mode::Live : Mode::Record;
}

// Returns true while a flip is still being debounced
bool pollSwitch() {
    static Mode stable = switchMode();
    static Mode last_raw = stable;
    static uint32_t changed_at = 0;

    Mode raw = switchMode();
    if (raw != last_raw) {
        last_raw = raw;
        changed_at = millis();
    } else if (raw != stable && millis() - changed_at >= SWITCH_DEBOUNCE_MS) {
        stable = raw;
        setMode(stable);
    }
    return raw != stable;
}

// --- Power ---

// True during the periodic awake window that lets a newly plugged-in
// computer enumerate USB (see USB_PROBE_PERIOD_MS in config.h).
bool usbProbeWindow() {
    static uint32_t window_start = 0;
    uint32_t now = millis();
    if (now - window_start >= USB_PROBE_PERIOD_MS) window_start = now;
    return now - window_start < USB_PROBE_WINDOW_MS;
}

// Waits up to `ms`: light sleep on battery, short delay otherwise.
void idle(uint32_t ms, bool switch_pending) {
    bool can_sleep = LIGHT_SLEEP_ON_BATTERY && !switch_pending && !usbPlugged() &&
                     millis() > LIGHT_SLEEP_AFTER_BOOT_MS && !usbProbeWindow() && ms >= 20;
    if (!can_sleep) {
        delay(min(ms, (uint32_t)10));  // lets the CPU idle instead of spinning
        return;
    }
    Serial.flush();
    // Wake on the update timer, or as soon as SW1 moves away from its
    // current position
    gpio_wakeup_enable((gpio_num_t)PIN_SWITCH,
                       digitalRead(PIN_SWITCH) ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
    esp_light_sleep_start();  // GPIO outputs (OLED power, TMEAS, SD CS) hold their levels
    gpio_wakeup_disable((gpio_num_t)PIN_SWITCH);
}

// --- Serial commands ---

void handleCommand(const String& cmd) {
    unsigned long ms;
    if (sscanf(cmd.c_str(), "interval %lu", &ms) == 1) {
        setUpdateInterval(ms);
    } else {
        Serial.println("Commands: 'interval <ms>'");
    }
}

void pollSerial() {
    static String line;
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
}

// --- Main ---

void setup() {
    setCpuFrequencyMhz(CPU_FREQ_MHZ);
    Serial.begin(115200);
    // Never block on Serial. With a computer attached but no terminal
    // reading the port, the TX buffer fills and every print would otherwise
    // wait up to 20 x 100 ms - the firmware looks dead until a monitor is
    // opened and drains it. Unread output is dropped instead.
    Serial.setTxTimeoutMs(0);
    // Wait briefly for a USB host, but keep going without one so the
    // logger also runs on battery.
    while (!Serial && millis() < 2000) { delay(10); }
    Serial.println("Alfa-C Datalogger starting.");

    pinMode(PIN_SWITCH, INPUT_PULLUP);
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_SD_CS, HIGH);  // keep the card deselected until SD.begin()
    prg_led.begin();

    i2cBusBegin();
    Serial.println("Scanning I2C bus...");
    i2cScan(Serial);

    ina226_ok = ina226.begin();
    Serial.println(ina226_ok ? "INA226 ready." : "ERROR: INA226 not found.");

    ads1115_ok = ads1115.begin();
    if (ads1115_ok) pt1000.begin(ads1115);
    Serial.println(ads1115_ok ? "ADS1115 ready." : "ERROR: ADS1115 not found.");

    fuel_gauge_ok = fuel_gauge.begin();
    Serial.println(fuel_gauge_ok ? "MAX17048 ready." : "ERROR: MAX17048 not found.");

    oled_ok = oled.begin();
    Serial.println(oled_ok ? "OLED ready." : "ERROR: OLED not found.");
    if (oled_ok) oled.setDisplayOn(false);  // setMode() below wakes it in live mode

    if (SD_CARD_DETECT_ENABLED) {
        Serial.printf("SD card detect: %s\n", SdLogger::cardPresent() ? "card inserted" : "no card");
    }

    setUpdateInterval(update_interval_ms);
    last_reading = readSensors();
    setMode(switchMode());
    Serial.println(CSV_HEADER);
}

void loop() {
    bool switch_pending = pollSwitch();
    pollSerial();

    static uint32_t last_update = 0;
    uint32_t since = millis() - last_update;
    if (since < update_interval_ms) {
        idle(update_interval_ms - since, switch_pending);
        return;
    }
    last_update = millis();

    showLed(true);
    last_reading = readSensors();
    char line[96];
    formatReading(line, sizeof(line), last_reading);
    Serial.println(line);

    if (mode == Mode::Record) {
        recordReading(line);
        showLed(true);  // SD may have failed or come back - show the new status
    }
    updateOled();  // after recording, so REC / NO SD is current
    updateLed();
}
