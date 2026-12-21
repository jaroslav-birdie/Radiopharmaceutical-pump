#pragma once
#include <Arduino.h>
#include "config.h"

// 5-tlačítková klávesnice (10ml, 20ml, START, PAUSE/PLAY, STOP).
// Tlačítka spínají proti GND, vstupy s pull-upy -> aktivní LOW.
// 10 ml a "20 ml" sdílí analogový vstup (dělič, viz config.h).
// Debounce přes millis().
// HW zatím není připojen: s pull-upy jsou vstupy trvale HIGH a modul
// je neaktivní; funkci plnohodnotně supluje serial_input.

enum Key : uint8_t {
    KEY_10ML = 0,
    KEY_20ML,
    KEY_START,
    KEY_PAUSE,
    KEY_STOP,
    KEY_COUNT
};

class Keyboard {
public:
    void begin();
    void update();
    bool pressed(Key k);                 // true jednou za stisk (event se spotřebuje)

private:
    uint8_t  level(uint8_t i) const;
    uint16_t adc_;                       // poslední hodnota děliče 10/20 ml
    uint32_t adcT_;
    uint8_t  lastLevel_[KEY_COUNT];
    uint32_t lastChange_[KEY_COUNT];
    bool     event_[KEY_COUNT];
};
