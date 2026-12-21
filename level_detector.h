#pragma once
#include <stdint.h>
#include "config.h"

// Detekce kritické hladiny ze dvou prstenců (C1 spodní, C3 horní).
// Přepis ze sketche tools/level_stop; prahy z testu 17 (plně kruhové
// prstence, 21. 12.: hladina po zastavení 8,05 +- 0,10 mm, zbytek 4,03 ml). Čistá logika bez I/O, bez času,
// bez rychlosti a bez objemu vzduchu - jen porovnání hodnot signálu.
// Stejný soubor se překládá i na PC a přehrávají se přes něj logy testů.
//
// Vzorky se předávají JEN s otevřeným pacientem (feed). Když se pacient
// zavře (doplnění vzduchu, pauza s uzavřením), volá se flowBreak():
// zahodí se rozpracovaný koš a porovnání pro skok, okno a maxima zůstávají.
//
// Zastaví PRVNÍ z:
//   podíl    C3/C1 (okno) <= LVL_STOP_Q_MAX          - od začátku tlačení
//   šablona  C3 <= LVL_STOP_C3_FRAC x vlastní maximum - po aktivaci
//   vrchol   C1 - C3 kleslo o LVL_PEAK_DROP výšky hrbu (záloha)
//   skok     koš C1 o LVL_STEP_DROP pod větším ze 2 předchozích = porucha
//            (jen po aktivaci - před ní ho spouští otevření ventilu)
// Aktivace: C3 (okno) <= LVL_ARM_FRAC x vlastní maximum.
// Navíc:
//   po doplnění  první koš po flowBreak() s C3/C1 <= LVL_RESUME_BIN_Q_MAX
//   předstop     (jen setPreStop) okno C3/C1 <= LVL_PRE_Q_MAX a C1 >= LVL_PRE_L1_MIN


enum LevelResult : uint8_t {
    LVL_NONE = 0,
    LVL_STOP_RATIO,          // podíl C3/C1
    LVL_STOP_TEMPLATE,       // šablona C3 / max C3
    LVL_STOP_PEAK,           // záloha: vrchol C1 - C3
    LVL_FAULT_STEP,          // skok C1 - poslední záchrana, porucha
    LVL_STOP_RESUME,         // první koš po doplnění vzduchu už pod cílem
    LVL_PRE_STOP             // Fáze 1a: předvytlačení hotovo (ne kritická hladina)
};

// Bity kontroly shody se šablonou (jen informace, nezastavují)
#define LVL_FIT_C1_EARLY     0x01   // C1 klesá dřív, než C3 dosáhlo LVL_FIT_C3_ZONE
#define LVL_FIT_NO_RISE      0x02   // C1 - C3 nevzrostlo, ač C3 kleslo
#define LVL_FIT_MAX_OFF      0x08   // maximum C3 nebylo z plató (C3/C1 v maximu nízko)

class LevelDetector {
public:
    void reset();                        // nové tlačení (Fáze 1 / iterace)
    void flowBreak();                    // pacient zavřen - přerušení toku
    LevelResult feed(float c1, float c3);   // vzorek s otevřeným pacientem
    void setPreStop(bool on) { preStop_ = on; }   // Fáze 1a (po reset())

    uint8_t fitFlags() const { return fitMask_ & (LVL_FIT_C1_EARLY | LVL_FIT_NO_RISE | LVL_FIT_MAX_OFF); }
    bool  armed() const { return armed_; }
    float winC1() const { return w1_; }       // okno při posledním vyhodnocení
    float winC3() const { return w3_; }
    float maxC3() const { return c3Max_; }
    float qAtMax() const { return qAtMax_; }

private:
    LevelResult bin(float c1, float c3);
    LevelResult window();
    void checkFit(float d);

    float    accC1_ = 0.0f, accC3_ = 0.0f;
    uint8_t  accN_ = 0;
    float    binC1_[LVL_WIN_BINS];
    float    binC3_[LVL_WIN_BINS];
    uint8_t  binHead_ = 0, binCount_ = 0;
    float    prevBinC1_ = -1.0f, prev2BinC1_ = -1.0f;
    bool     armed_ = false, haveD0_ = false;
    float    d0_ = 0.0f, dMax_ = -1e9f;
    float    c1Max_ = -1e9f, c3Max_ = -1e9f, qAtMax_ = 0.0f;
    float    w1_ = 0.0f, w3_ = 0.0f;
    uint8_t  fitMask_ = 0;               // bit 0x04 = kontrola nárůstu provedena
    bool     done_ = false;              // výsledek už vydán
    bool     preStop_ = false;           // Fáze 1a: hlídat předstop
    bool     resumeBin_ = false;         // příští koš je první po doplnění
};
