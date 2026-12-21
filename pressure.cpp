#include "pressure.h"

// Krátká prodleva ~0,25 us (HX710B: SCK HIGH i LOW min. 0,2 us).
static inline void pulseWait() {
    __asm__ __volatile__("nop\n\tnop\n\tnop\n\tnop\n\t");
}

void PressureSensor::begin() {
    pinMode(PIN_PRESS_SCK, OUTPUT);
    digitalWrite(PIN_PRESS_SCK, LOW);    // LOW = čip měří (HIGH > 60 us = spánek)
    pinMode(PIN_PRESS_DOUT, INPUT_PULLUP);   // bez modulu trvale HIGH = nic hotovo
    sckOut_ = portOutputRegister(digitalPinToPort(PIN_PRESS_SCK));
    doutIn_ = portInputRegister(digitalPinToPort(PIN_PRESS_DOUT));
    sckMask_ = digitalPinToBitMask(PIN_PRESS_SCK);
    doutMask_ = digitalPinToBitMask(PIN_PRESS_DOUT);
}

// 27 pulzů SCK (24 datových bitů + volba vstupu/rychlosti), ~40 us.
// Přerušení zakázáno jen po dobu jednoho pulzu (SCK HIGH < 60 us).
int32_t PressureSensor::shiftIn() {
    uint32_t v = 0;
    for (uint8_t i = 0; i < PRESS_SCK_PULSES; i++) {
        uint8_t sreg = SREG;
        cli();
        *sckOut_ |= sckMask_;
        pulseWait();
        bool bit = (*doutIn_ & doutMask_) != 0;
        *sckOut_ &= (uint8_t)~sckMask_;
        SREG = sreg;
        if (i < PRESS_DATA_BITS) {
            v = (v << 1) | (bit ? 1UL : 0UL);
        }
        pulseWait();
    }
    if (v & 0x800000UL) {                // 24bitový dvojkový doplněk -> 32 bitů
        v |= 0xFF000000UL;
    }
    return (int32_t)v;
}

void PressureSensor::update() {
    uint32_t now = millis();
    if (*doutIn_ & doutMask_) {          // převod ještě není hotový
        if (now - lastT_ > PRESS_TIMEOUT_MS) {
            ok_ = false;
        }
        return;
    }
    raw_ = shiftIn();
    lastT_ = now;
    ok_ = true;
    sat_ = raw_ >= PRESS_RAW_SAT || raw_ <= -PRESS_RAW_SAT;
    if (taring_) {
        tareSum_ += (float)raw_;
        tareN_++;
    }
}

float PressureSensor::kPa() const {
    return (float)(raw_ - tare_) / PRESS_COUNTS_PER_KPA;
}

void PressureSensor::startTare() {
    tareSum_ = 0.0f;
    tareN_ = 0;
    taring_ = true;
}

void PressureSensor::finishTare() {
    taring_ = false;
    if (tareN_ > 0) {
        tare_ = (int32_t)(tareSum_ / tareN_);
    }
}
