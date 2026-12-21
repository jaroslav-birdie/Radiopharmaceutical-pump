#pragma once
#include <Arduino.h>
#include "config.h"

// Tlakový modul HX710B (+ snímač MPS20N0040D, 0-40 kPa relativně).
// Rozhraní není I2C: SCK + DOUT. DOUT v LOW = převod hotový, 24 bitů se
// vysune 24 pulzy SCK (MSB první), 27 pulzů celkem = příští převod
// diferenciální 40 Hz. SCK v HIGH déle než 60 us čip uspí, proto se
// každý pulz generuje se zakázaným přerušením.
// Zatím JEN MĚŘENÍ (zápis do logu) - o ničem v procesu nerozhoduje.
// Snímač je ve vzduchové větvi u lahvičky (mezi portem V vzduchového
// ventilu a vzduchovou jehlou), nikdy na kapalinové cestě.

class PressureSensor {
public:
    void  begin();
    void  update();                      // neblokující: přečte hotový převod
    bool  present() const { return ok_; }   // data přišla v posl. PRESS_TIMEOUT_MS
    bool  saturated() const { return sat_; }
    int32_t raw() const { return raw_; }
    bool  doutHigh() const { return (*doutIn_ & doutMask_) != 0; }   // stav pinu DOUT (diagnostika)
    float kPa() const;                   // tlak vůči nule z kalibrace
    void  startTare();                   // nula = průměr od startTare...
    void  finishTare();                  // ... do finishTare (atmosféra)

private:
    int32_t shiftIn();

    volatile uint8_t *sckOut_ = 0;
    volatile uint8_t *doutIn_ = 0;
    uint8_t  sckMask_ = 0;
    uint8_t  doutMask_ = 0;
    int32_t  raw_ = 0;
    int32_t  tare_ = 0;
    float    tareSum_ = 0.0f;
    uint16_t tareN_ = 0;
    bool     taring_ = false;
    bool     ok_ = false;
    bool     sat_ = false;
    uint32_t lastT_ = 0;
};
