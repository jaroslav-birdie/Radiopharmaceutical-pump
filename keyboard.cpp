#include "keyboard.h"

// START, PAUSE, STOP: vlastní digitální piny. 10 ml a "20 ml": dělič na
// PIN_KEY_LADDER (pin 0 = analogová klávesa).
static const uint8_t KEY_PINS[KEY_COUNT] = {
    0, 0, PIN_KEY_START, PIN_KEY_PAUSE, PIN_KEY_STOP
};

void Keyboard::begin() {
    pinMode(PIN_KEY_LADDER, INPUT_PULLUP);   // bez tlačítek ~1023
    adc_ = 1023;
    adcT_ = 0;
    for (uint8_t i = 0; i < KEY_COUNT; i++) {
        if (KEY_PINS[i] != 0) {
            pinMode(KEY_PINS[i], INPUT_PULLUP);
        }
        lastLevel_[i] = HIGH;
        lastChange_[i] = 0;
        event_[i] = false;
    }
}

// Úroveň klávesy (LOW = stisk); analogové klávesy z posledního ADC.
uint8_t Keyboard::level(uint8_t i) const {
    if (i == KEY_20ML) {
        return adc_ <= KEY_ADC_20ML_MAX ? LOW : HIGH;
    }
    if (i == KEY_10ML) {
        return (adc_ > KEY_ADC_20ML_MAX && adc_ < KEY_ADC_10ML_MAX) ? LOW : HIGH;
    }
    return digitalRead(KEY_PINS[i]);
}

// Detekce sestupné hrany s debounce – událost se uloží do event_[].
void Keyboard::update() {
    uint32_t now = millis();
    if (now - adcT_ >= KEY_ADC_MS) {
        adcT_ = now;
        adc_ = analogRead(PIN_KEY_LADDER);
    }
    for (uint8_t i = 0; i < KEY_COUNT; i++) {
        uint8_t lv = level(i);
        if (lv != lastLevel_[i] && (now - lastChange_[i]) >= KEY_DEBOUNCE_MS) {
            lastChange_[i] = now;
            if (lv == LOW) {
                event_[i] = true;        // stisk (aktivní LOW)
            }
            lastLevel_[i] = lv;
        }
    }
}

bool Keyboard::pressed(Key k) {
    if (k >= KEY_COUNT || !event_[k]) {
        return false;
    }
    event_[k] = false;
    return true;
}
