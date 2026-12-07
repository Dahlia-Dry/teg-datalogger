#pragma once

#include <Arduino.h>
#include <SD.h>

// CSV logging to the microSD card (SPI pins in pins.h). Each start()
// creates the next unused /log_NNNN.csv, so every recording session
// gets its own file - there's no RTC on the board to name files by date.
class SdLogger {
public:
    // Mounts the card, creates a new file and writes `header` as its
    // first line. Returns false if there's no card, it won't mount, or
    // the file can't be created.
    bool start(const char* header);

    // Appends one line. Returns false (and stops logging) if the card
    // has been pulled (via card-detect) or the write fails (e.g. full).
    bool writeLine(const char* line);

    // Flushes, closes the file and unmounts the card.
    void stop();

    bool active() const { return file_; }
    const char* path() const { return path_; }

    // Card-detect switch state (polarity set in config.h). Always true
    // if SD_CARD_DETECT_ENABLED is false.
    static bool cardPresent();

private:
    File file_;
    char path_[20] = "";
    uint16_t rows_since_flush_ = 0;
};
