#pragma once
#include <Arduino.h>
#include "config.h"

// Vlastní minimální textový driver OLED SH1106 128x64 (I2C).
// Bez framebufferu – text se zapisuje přímo po stránkách (8 řádků po 8 px),
// SRAM náklady ~0 B, font 5x7 v PROGMEM. Žádná externí knihovna.
// Kreslení jednoho řádku trvá ~3 ms – volat JEN když stojí krokové motory!

class PumpDisplay {
public:
    void begin();
    void clear();
    // Vypíše text (max 21 znaků) na řádek 0-7; zbytek řádku se smaže.
    void drawRow(uint8_t row, const char *text);
    // Zapíše n bajtů (svislé sloupce 8 px) do stránky page od sloupce col.
    // Jedna stránka, pár bajtů (~0,9 ms) - indikátor akce za jízdy motoru.
    void drawStrip(uint8_t page, uint8_t col, const uint8_t *data, uint8_t n);

private:
    void setWindow(uint8_t row, uint8_t col = 0);
    bool present_ = false;
};
