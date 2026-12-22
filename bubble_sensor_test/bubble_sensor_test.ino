// ============================================================
//  Test ultrazvukového senzoru bublin MLU02-225S (Sichuan Miaoli)
//
//  Samostatný testovací sketch – NENÍ součástí produkčního firmwaru
//  a nesdílí s ním config.h. Žádné motory, serva ani FDC1004:
//  jen senzor na D11/D12 a výpis na Serial (115200 Bd).
//
//  SENZOR (údaje prodejce, AliExpress 1005012090033726):
//    5 VDC, max. 14 mA, dva doplňkové TTL výstupy (5 V / 0 V),
//    odezva < 500 us, zaručená bublina >= 15 ul (v hadičce ID 1,8 mm
//    úsek ~5,9 mm), měkká hadička s vnějším průměrem 3,5–4,5 mm,
//    konektor SH1.0-5P, upevnění 2x díra 2,5 mm, rozteč 24,5 mm.
//
//  ZAPOJENÍ:
//    červený  +5 V                    -> 5V
//    černý    GND                     -> GND
//    žlutý    HIGH = kapalina         -> D11 (kanál A, interní pull-up)
//    zelený   LOW  = kapalina         -> D12 (kanál B, interní pull-up)
//    Žádné externí rezistory: s 10 kOhm z D11 na GND hlásil žlutý
//    v kapalině vzduch (22. 12.) – výstup nejspíš jen stahuje k zemi
//    (otevřený kolektor), HIGH dodá až pull-up. Ověřit multimetrem.
//    hnědý    signál autotestu        -> ZATÍM NEPŘIPOJOVAT (směr a
//             význam neznámé; nejdřív změřit multimetrem proti GND)
//  Režim jen kanálu A: příkaz 'd' (nebo DUAL_DEFAULT 0).
//
//  PROČ DVA KANÁLY: výstupy jsou doplňkové (A = not B), každý trvalý
//  stav "A == B" je NESOULAD = porucha vodiče nebo napájení.
//  Utržený ZELENÝ se čte jako vzduch (bezpečné) – v plné hadičce hned
//  NESOULAD. Utržený ŽLUTÝ se čte jako kapalina: v plné hadičce se
//  neprojeví (ověřeno 22. 12.), až s prvním vzduchem (NESOULAD) –
//  vzduch tedy zachytí zelený kanál vždy. Žlutý se ověří při každém
//  startu: suchá hadička musí dát A=0 (výstup aktivně stahuje k zemi).
//
//  POSTUP TESTU:
//    1. Bez hadičky                      -> čekáme VZDUCH
//    2. Suchá hadička v drážce           -> VZDUCH
//    3. Hadička naplněná vodou           -> KAPALINA
//    4. Stříkačkou protlačit vodu s bublinami -> úseky vzduchu
//       (délka pulzu, odhad objemu při průtoku FLOW_ML_PER_S)
//    5. Odpojit zelený: plná hadička -> NESOULAD hned.
//       Odpojit žlutý: suchá hadička -> NESOULAD hned, plná až se vzduchem.
//
//  PŘÍKAZY (Serial Monitor, 115200 Bd):
//    ?  stav a statistika     r  vynulovat statistiku
//    p  periodický stav zap/vyp
//    v  výpis každé hrany (surové úrovně A/B, posun mezi kanály)
//    d  dva kanály / jen kanál A
//    a  práh alarmu: "a" + Enter vypíše, "a0.5" + Enter nastaví [ml]
//
//  ALARM: úsek vzduchu delší než práh (výchozí ALARM_AIR_ML_DEFAULT)
//  se ohlásí HNED při jeho dosažení, ne až po průchodu bubliny. Práh
//  v ml se přepočte na čas při průtoku FLOW_ML_PER_S.
// ============================================================
#include <Arduino.h>

// === PINY (PCINT0 skupina = port B, D8–D13; INT0/INT1 drží enkodér) ===
#define PIN_BUBBLE_A          11      // PB3 / PCINT3 – žlutý vodič
#define PIN_BUBBLE_B          12      // PB4 / PCINT4 – zelený vodič
#define LIQUID_LEVEL_A        HIGH    // úroveň kanálu A pro "kapalina"
#define LIQUID_LEVEL_B        LOW     // úroveň kanálu B pro "kapalina"
// Režim vstupů (výstupy senzoru stahují k zemi, HIGH dodá pull-up)
#define INPUT_MODE_A          INPUT_PULLUP
#define INPUT_MODE_B          INPUT_PULLUP
#define DUAL_DEFAULT          1       // 1 = kontrola obou kanálů, 0 = jen A

// === VYHODNOCENÍ ===
#define MISMATCH_MAX_US     2000UL    // nesoulad A/B kratší = přechod hrany,
                                      // delší = porucha (vodič, napájení);
                                      // 4x odezva senzoru (< 500 us)
#define STATUS_PERIOD_MS    1000UL    // perioda periodického výpisu stavu
#define BAUD_RATE           115200

// === HADIČKA A PRŮTOK (jen pro odhad objemu z délky pulzu) ===
// Pacientská hadička AGmed 1,8 x 450 mm LL: ID 1,8 mm, OD 3 mm (změřeno;
// pod rozsahem senzoru 3,5–4,5 mm, v drážce sedí těsně – ověřit testem)
#define TUBE_ID_MM            1.8f    // vnitřní průměr pacientské hadičky
#define FLOW_ML_PER_S         0.25f   // průtok při aplikaci (1 ml / 4 s)
#define UL_PER_ML          1000.0f
#define US_PER_S        1000000.0f
#define US_PER_MS          1000UL
#define MM3_PER_ML         1000.0f

// === ALARM VZDUCHU (práh nastavitelný za běhu příkazem 'a') ===
#define ALARM_AIR_ML_DEFAULT  0.5f    // úsek vzduchu >= práh -> ALARM
#define ALARM_AIR_ML_MIN      0.01f   // povolený rozsah příkazu 'a'
#define ALARM_AIR_ML_MAX      2.0f
#define CMD_BUF_SIZE            8     // číslo za příkazem 'a'

// === KRUHOVÝ BUFFER HRAN (plní ISR, čte loop) ===
#define EDGE_BUF_SIZE         32      // mocnina 2
#define LV_A                0x01      // bit kanálu A v uložené úrovni
#define LV_B                0x02      // bit kanálu B

enum LineState : uint8_t {
    LS_LIQUID = 0,
    LS_GAS,
    LS_MISMATCH
};

static volatile uint32_t edgeUs[EDGE_BUF_SIZE];
static volatile uint8_t  edgeLv[EDGE_BUF_SIZE];
static volatile uint8_t  edgeHead = 0;
static volatile uint8_t  edgeTail = 0;
static volatile uint8_t  edgeLost = 0;     // přetečení bufferu
static volatile uint8_t  isrLastLv = 0;

static volatile uint8_t *regA;             // vstupní registry a masky
static volatile uint8_t *regB;             // (předpočítané pro ISR)
static uint8_t maskA;
static uint8_t maskB;

// --- vyhodnocení (jen loop) ---
static bool      dual = DUAL_DEFAULT;
static bool      verbose = false;
static bool      periodic = true;
static LineState stable = LS_GAS;          // poslední ustálený stav
static uint32_t  stableUs = 0;             // jeho začátek
static bool      inMismatch = false;       // probíhá krátký nesoulad
static uint32_t  mismatchUs = 0;
static uint8_t   curLv = 0;
static uint32_t  lastEdgeUs = 0;           // pro posun mezi hranami (verbose)
static uint8_t   reportedLost = 0;

// --- statistika ---
static uint16_t gasCount = 0;
static uint32_t gasMinUs = 0xFFFFFFFFUL;
static uint32_t gasMaxUs = 0;
static uint16_t mismatchCount = 0;
static uint16_t alarmCount = 0;

// --- alarm vzduchu ---
static float    alarmMl = ALARM_AIR_ML_DEFAULT;
static uint32_t alarmUs = 0;               // práh přepočtený na čas
static bool     alarmed = false;           // aktuální úsek už ohlášen

// --- zadání čísla za příkazem 'a' ---
static bool     cmdActive = false;
static char     cmdBuf[CMD_BUF_SIZE];
static uint8_t  cmdLen = 0;
static uint32_t lastStatusMs = 0;

static const char TXT_LIQUID[]   PROGMEM = "KAPALINA";
static const char TXT_GAS[]      PROGMEM = "VZDUCH";
static const char TXT_MISMATCH[] PROGMEM = "NESOULAD";
static const char *const STATE_TXT[] PROGMEM = {
    TXT_LIQUID, TXT_GAS, TXT_MISMATCH
};

// Aktuální úrovně obou kanálů jako bity LV_A / LV_B.
static inline uint8_t readLevels() {
    uint8_t lv = 0;
    if (*regA & maskA) {
        lv |= LV_A;
    }
    if (*regB & maskB) {
        lv |= LV_B;
    }
    return lv;
}

// ISR jen uloží čas a úrovně – vyhodnocení a výpis běží v loop().
ISR(PCINT0_vect) {
    uint8_t lv = readLevels();
    if (lv == isrLastLv) {
        return;
    }
    isrLastLv = lv;
    uint8_t next = (edgeHead + 1) & (EDGE_BUF_SIZE - 1);
    if (next == edgeTail) {
        if (edgeLost < 255) {
            edgeLost++;
        }
        return;
    }
    edgeUs[edgeHead] = micros();
    edgeLv[edgeHead] = lv;
    edgeHead = next;
}

static void printStateName(LineState s) {
    Serial.print((const __FlashStringHelper *)pgm_read_ptr(&STATE_TXT[s]));
}

// Doba v µs vypsaná jako ms se 3 desetinnými místy (bez floatu).
static void printUsAsMs(uint32_t us) {
    Serial.print(us / US_PER_MS);
    Serial.print('.');
    uint16_t frac = us % US_PER_MS;
    if (frac < 100) {
        Serial.print('0');
    }
    if (frac < 10) {
        Serial.print('0');
    }
    Serial.print(frac);
    Serial.print(F(" ms"));
}

static void printTimestamp(uint32_t us) {
    Serial.print('[');
    printUsAsMs(us);
    Serial.print(F("] "));
}

// Odhad objemu a délky úseku vzduchu z doby průchodu při FLOW_ML_PER_S.
static void printGasEstimate(uint32_t durUs) {
    float durS = durUs / US_PER_S;
    float areaMm2 = PI * TUBE_ID_MM * TUBE_ID_MM / 4.0f;
    float speedMmS = FLOW_ML_PER_S * MM3_PER_ML / areaMm2;
    Serial.print(F("  ~"));
    Serial.print(durS * FLOW_ML_PER_S * UL_PER_ML, 2);
    Serial.print(F(" ul, ~"));
    Serial.print(durS * speedMmS, 1);
    Serial.print(F(" mm (pri "));
    Serial.print(FLOW_ML_PER_S, 2);
    Serial.println(F(" ml/s)"));
}

static LineState decode(uint8_t lv) {
    bool liqA = ((lv & LV_A) != 0) == (LIQUID_LEVEL_A == HIGH);
    if (!dual) {
        return liqA ? LS_LIQUID : LS_GAS;
    }
    bool liqB = ((lv & LV_B) != 0) == (LIQUID_LEVEL_B == HIGH);
    if (liqA && liqB) {
        return LS_LIQUID;
    }
    if (!liqA && !liqB) {
        return LS_GAS;
    }
    return LS_MISMATCH;
}

// Změna ustáleného stavu: výpis a statistika ukončeného úseku.
static void transition(LineState to, uint32_t atUs) {
    uint32_t durUs = atUs - stableUs;
    printTimestamp(atUs);
    printStateName(stable);
    Serial.print(F(" -> "));
    printStateName(to);
    Serial.print(F("  (trvalo "));
    printUsAsMs(durUs);
    Serial.println(')');
    if (stable == LS_GAS) {
        gasCount++;
        if (durUs < gasMinUs) {
            gasMinUs = durUs;
        }
        if (durUs > gasMaxUs) {
            gasMaxUs = durUs;
        }
        Serial.print(F("  usek vzduchu #"));
        Serial.print(gasCount);
        printGasEstimate(durUs);
    }
    if (to == LS_MISMATCH) {
        mismatchCount++;
        Serial.println(F("  *** NESOULAD A/B - vodic, napajeni?"));
    }
    stable = to;
    stableUs = atUs;
    alarmed = false;                     // nový úsek - alarm znovu možný
}

// Nové úrovně z ISR. Krátký nesoulad A/B (hrany kanálů nejsou přesně
// současně) se pohltí jako přechod; trvalý řeší checkMismatchTimeout().
static void onLevels(uint8_t lv, uint32_t us) {
    curLv = lv;
    LineState s = decode(lv);
    if (s == LS_MISMATCH && stable != LS_MISMATCH) {
        if (!inMismatch) {
            inMismatch = true;
            mismatchUs = us;
        }
        return;
    }
    uint32_t atUs = us;
    if (inMismatch) {
        inMismatch = false;
        atUs = mismatchUs;               // přechod začal první hranou
    }
    if (s != stable) {
        transition(s, atUs);
    }
}

static void checkMismatchTimeout() {
    if (inMismatch && (micros() - mismatchUs) >= MISMATCH_MAX_US) {
        inMismatch = false;
        transition(LS_MISMATCH, mismatchUs);
    }
}

static void printEdge(uint8_t lv, uint32_t us) {
    printTimestamp(us);
    Serial.print(F("hrana A="));
    Serial.print((lv & LV_A) ? 1 : 0);
    Serial.print(F(" B="));
    Serial.print((lv & LV_B) ? 1 : 0);
    Serial.print(F("  od predchozi "));
    printUsAsMs(us - lastEdgeUs);
    Serial.println();
}

// Zpracování všech hran nashromážděných v ISR.
static void drainEdges() {
    while (edgeTail != edgeHead) {
        uint8_t i = edgeTail;
        uint32_t us = edgeUs[i];
        uint8_t lv = edgeLv[i];
        edgeTail = (i + 1) & (EDGE_BUF_SIZE - 1);
        if (verbose) {
            printEdge(lv, us);
        }
        lastEdgeUs = us;
        onLevels(lv, us);
    }
    uint8_t lost = edgeLost;
    if (lost != reportedLost) {
        reportedLost = lost;
        Serial.print(F("*** buffer hran pretekl, ztraceno "));
        Serial.println(lost);
    }
}

static void printStatus() {
    Serial.print(F("# stav="));
    printStateName(stable);
    Serial.print(F(" A="));
    Serial.print((curLv & LV_A) ? 1 : 0);
    Serial.print(F(" B="));
    Serial.print((curLv & LV_B) ? 1 : 0);
    Serial.print(dual ? F(" (2 kanaly)") : F(" (jen A)"));
    Serial.print(F(" | vzduch "));
    Serial.print(gasCount);
    Serial.print('x');
    if (gasCount > 0) {
        Serial.print(F(" min "));
        printUsAsMs(gasMinUs);
        Serial.print(F(" max "));
        printUsAsMs(gasMaxUs);
    }
    Serial.print(F(" | nesoulad "));
    Serial.print(mismatchCount);
    Serial.print(F("x | alarm "));
    Serial.print(alarmCount);
    Serial.println('x');
}

static void resetStats() {
    gasCount = 0;
    gasMinUs = 0xFFFFFFFFUL;
    gasMaxUs = 0;
    mismatchCount = 0;
    alarmCount = 0;
    Serial.println(F("# statistika vynulovana"));
}

// Výchozí stav podle aktuálních úrovní (start, přepnutí režimu).
static void restartState() {
    noInterrupts();
    curLv = readLevels();
    isrLastLv = curLv;
    interrupts();
    stable = decode(curLv);
    stableUs = micros();
    lastEdgeUs = stableUs;
    inMismatch = false;
    alarmed = false;
    Serial.print(F("# vychozi stav: "));
    printStateName(stable);
    Serial.println();
}

// Práh alarmu v ml -> doba úseku vzduchu při FLOW_ML_PER_S.
static void updateAlarmUs() {
    alarmUs = (uint32_t)(alarmMl / FLOW_ML_PER_S * US_PER_S);
}

static void printAlarmLimit() {
    Serial.print(F("# prah alarmu "));
    Serial.print(alarmMl, 2);
    Serial.print(F(" ml = "));
    printUsAsMs(alarmUs);
    Serial.print(F(" vzduchu (pri "));
    Serial.print(FLOW_ML_PER_S, 2);
    Serial.println(F(" ml/s)"));
}

// Úsek vzduchu dosáhl prahu - ohlásit hned, jednou za úsek.
static void checkAirAlarm() {
    if (stable != LS_GAS || alarmed) {
        return;
    }
    uint32_t now = micros();
    if (now - stableUs < alarmUs) {
        return;
    }
    alarmed = true;
    alarmCount++;
    printTimestamp(now);
    Serial.print(F("*** ALARM VZDUCH >= "));
    Serial.print(alarmMl, 2);
    Serial.println(F(" ml"));
}

// Nový práh z textu za 'a' (desetinná tečka i čárka).
static void applyAlarmCmd() {
    if (cmdLen == 0) {
        printAlarmLimit();
        return;
    }
    cmdBuf[cmdLen] = '\0';
    float ml = atof(cmdBuf);
    if (ml < ALARM_AIR_ML_MIN || ml > ALARM_AIR_ML_MAX) {
        Serial.print(F("# prah mimo rozsah "));
        Serial.print(ALARM_AIR_ML_MIN, 2);
        Serial.print(F(" - "));
        Serial.print(ALARM_AIR_ML_MAX, 2);
        Serial.println(F(" ml"));
        return;
    }
    alarmMl = ml;
    updateAlarmUs();
    printAlarmLimit();
}

// Znaky za příkazem 'a' až do konce řádku.
static void collectCmdChar(char c) {
    if (c == '\n' || c == '\r') {
        cmdActive = false;
        applyAlarmCmd();
        return;
    }
    if (c == ',') {
        c = '.';
    }
    bool numeric = (c >= '0' && c <= '9') || c == '.';
    if (numeric && cmdLen < CMD_BUF_SIZE - 1) {
        cmdBuf[cmdLen++] = c;
    }
}

static void handleSerial() {
    while (Serial.available() > 0) {
        char c = Serial.read();
        if (cmdActive) {
            collectCmdChar(c);
            continue;
        }
        switch (c) {
            case '?': printStatus(); break;
            case 'r': resetStats(); break;
            case 'p':
                periodic = !periodic;
                Serial.println(periodic ? F("# periodicky stav ZAP")
                                        : F("# periodicky stav VYP"));
                break;
            case 'v':
                verbose = !verbose;
                Serial.println(verbose ? F("# vypis hran ZAP")
                                       : F("# vypis hran VYP"));
                break;
            case 'd':
                dual = !dual;
                Serial.println(dual ? F("# rezim: 2 kanaly (A+B)")
                                    : F("# rezim: jen kanal A"));
                restartState();
                break;
            case 'a':
                cmdActive = true;
                cmdLen = 0;
                break;
            default: break;          // Enter, mezery a neznámé znaky
        }
    }
}

static void setupPins() {
    pinMode(PIN_BUBBLE_A, INPUT_MODE_A);
    pinMode(PIN_BUBBLE_B, INPUT_MODE_B);
    regA = portInputRegister(digitalPinToPort(PIN_BUBBLE_A));
    regB = portInputRegister(digitalPinToPort(PIN_BUBBLE_B));
    maskA = digitalPinToBitMask(PIN_BUBBLE_A);
    maskB = digitalPinToBitMask(PIN_BUBBLE_B);
    // Pin-change přerušení jen pro oba piny senzoru (vektor PCINT0
    // obsluhuje D8–D13 – oba piny musí zůstat v této skupině).
    *digitalPinToPCMSK(PIN_BUBBLE_A) |= _BV(digitalPinToPCMSKbit(PIN_BUBBLE_A));
    *digitalPinToPCMSK(PIN_BUBBLE_B) |= _BV(digitalPinToPCMSKbit(PIN_BUBBLE_B));
    PCIFR = _BV(digitalPinToPCICRbit(PIN_BUBBLE_A));   // smazat starý příznak
    PCICR |= _BV(digitalPinToPCICRbit(PIN_BUBBLE_A));
}

void setup() {
    Serial.begin(BAUD_RATE);
    Serial.println(F("# Test senzoru bublin MLU02-225S"));
    Serial.println(F("# A=D11 (zluty, H=kapalina) B=D12 (zeleny, L=kapalina)"));
    Serial.println(F("# prikazy: ? r p v d a"));
    updateAlarmUs();
    printAlarmLimit();
    setupPins();
    restartState();
    printStatus();
}

void loop() {
    drainEdges();
    checkMismatchTimeout();
    checkAirAlarm();
    handleSerial();
    if (periodic && (millis() - lastStatusMs >= STATUS_PERIOD_MS)) {
        lastStatusMs = millis();
        printStatus();
    }
}
