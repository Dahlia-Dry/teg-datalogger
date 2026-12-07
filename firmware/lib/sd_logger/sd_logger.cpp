#include "sd_logger.h"
#include <SPI.h>
#include "pins.h"
#include "config.h"

bool SdLogger::cardPresent() {
    if (!SD_CARD_DETECT_ENABLED) return true;
    pinMode(PIN_SD_CD, INPUT_PULLUP);  // no external pull-up on the CD net
    return (digitalRead(PIN_SD_CD) == LOW) == SD_CD_LOW_MEANS_INSERTED;
}

bool SdLogger::start(const char* header) {
    stop();
    if (!cardPresent()) return false;

    SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
    if (!SD.begin(PIN_SD_CS, SPI, SD_SPI_FREQ_HZ)) {
        SPI.end();
        return false;
    }

    for (uint16_t n = 1; n <= 9999; n++) {
        snprintf(path_, sizeof(path_), "/log_%04u.csv", n);
        if (!SD.exists(path_)) break;
    }
    file_ = SD.open(path_, FILE_WRITE);
    if (!file_ || !file_.println(header)) {
        stop();
        return false;
    }
    file_.flush();
    rows_since_flush_ = 0;
    return true;
}

bool SdLogger::writeLine(const char* line) {
    if (!file_) return false;
    // Writes are buffered, so println() can still "succeed" after the
    // card is pulled - check card-detect too.
    if (!cardPresent() || !file_.println(line)) {
        stop();
        return false;
    }
    if (++rows_since_flush_ >= SD_FLUSH_EVERY_N_ROWS) {
        file_.flush();
        rows_since_flush_ = 0;
    }
    return true;
}

void SdLogger::stop() {
    if (file_) {
        file_.flush();
        file_.close();
    }
    SD.end();
    SPI.end();
}
