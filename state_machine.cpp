#include "state_machine.h"
#include <Wire.h>
#include <EEPROM.h>

// Názvy stavů pro OLED (ASCII, max 21 znaků).
static const char SN_INIT[]     PROGMEM = "Inicializace";
static const char SN_READY[]    PROGMEM = "Priprava systemu";
static const char SN_CALIB[]    PROGMEM = "Kalibrace";
static const char SN_P1[]       PROGMEM = "Faze 1";
static const char SN_ITER[]     PROGMEM = "Iterace";
static const char SN_DONE[]     PROGMEM = "Dokonceno";
static const char SN_PAUSED[]   PROGMEM = "POZASTAVENO";
static const char SN_ALARM[]    PROGMEM = "ALARM VZDUCH";
static const char SN_ESTOP[]    PROGMEM = "NOUZOVY STOP";
static const char SN_ERROR[]    PROGMEM = "CHYBA";

static const char *const STATE_NAMES[ST_STATE_COUNT] PROGMEM = {
    SN_INIT, SN_READY, SN_CALIB,
    SN_P1, SN_P1, SN_P1, SN_P1,
    SN_ITER, SN_ITER, SN_ITER, SN_ITER,
    SN_DONE, SN_PAUSED, SN_ALARM, SN_ESTOP, SN_ERROR
};

// Popisy kroků procesu pro výpis (krokovací režim, změna stavu).
static const char SD_PUSH[]     PROGMEM = "TLACENI do kriticke hladiny";
static const char SD_RESUME[]   PROGMEM = "TLACENI po doplneni";
static const char SD_EQUALIZE[] PROGMEM = "VYROVNANI tlaku";
static const char SD_FILL[]     PROGMEM = "DOPLNENI vzduchu";
static const char SD_SALINE[]   PROGMEM = "PRIDANI roztoku";

// Texty použité víckrát - v PROGMEM jen jednou.
#define FP(s) ((const __FlashStringHelper *)(s))
static const char S_ML_AIR_SF[] PROGMEM = " ml vzduchu (S-F)";
static const char S_FDC_NONE[] PROGMEM = "# *** FDC1004 neodpovida";
static const char S_AIR_SYR[] PROGMEM = "  vzduch ve strikacce ";
static const char S_ENTER[] PROGMEM = " Enter = pokracovat";

static bool isProcessState(State s) {
    return s >= ST_P1_PUSH_AIR && s <= ST_ITER_ADD_SALINE;
}

// Skládání řádku displeje bez snprintf. Vrací ukazatel na koncovou nulu.
static char *appendText(char *dst, const char *pgm) {
    strcpy_P(dst, pgm);
    return dst + strlen(dst);
}

static char *appendUint(char *dst, uint16_t v) {
    utoa(v, dst, 10);
    return dst + strlen(dst);
}

// Desetinné číslo s pevným počtem desetinných míst (bez snprintf/dtostrf).
static char *appendFixed(char *dst, float v, uint8_t dec) {
    uint32_t scale = 1;
    for (uint8_t i = 0; i < dec; i++) {
        scale *= 10;
    }
    uint32_t n = (uint32_t)(v * scale + 0.5f);
    dst = appendUint(dst, (uint16_t)(n / scale));
    if (dec > 0) {
        *dst++ = '.';
        for (uint32_t d = scale / 10; d > 0; d /= 10) {
            *dst++ = (char)('0' + (n / d) % 10);
        }
    }
    *dst = '\0';
    return dst;
}

// Výpis "<text><hodnota>" na Serial - společná funkce šetří flash.
static void sayVal(const __FlashStringHelper *label, float v, uint8_t digits) {
    Serial.print(label);
    Serial.print(v, digits);
}

// Na začátek logu mapu kanálů a prahy detekce - z každého logu je vidět,
// s jakým firmwarem a prahy běh jel.
static void printDetectConfig() {
    Serial.print(F("# Detekce: spodni C1=CIN"));
    Serial.print(CH_LOWER_CIN);
    Serial.print(F(" horni C3=CIN"));
    Serial.print(CH_UPPER_CIN);
    sayVal(F(" | stop L3/L1<="), LVL_STOP_Q_MAX, 2);
    sayVal(F(" sabl. L3/max<="), LVL_STOP_C3_FRAC, 2);
    sayVal(F(" start L3/L1>="), LVL_START_Q_MIN, 2);
    Serial.println();
}

// Pod-kroky ST_P1_PUSH_AIR / ST_ITER_PUSH_AIR (phase_).
enum PushPhase : uint8_t {
    PP_AIR_VALVE = 0,    // vzduchový ventil S<->V (lahvička uzavřena, pacient izolován)
    PP_AIR_SETTLE,       // dojezd ventilu
    PP_VALVE_WAIT,       // ustálení po ventilu
    PP_REST,             // klid: kontrola lahvičky a výchozího stavu
    PP_PRECOMP,          // předtlak (pacient izolován)
    PP_PRECOMP_SETTLE,   // klid po předtlaku
    PP_OPEN_WAIT,        // pacient otevřen, detektor běží, klid před tlačením
    PP_RESUME_OPEN,      // po doplnění vzduchu: otevírání pacienta
    PP_RESUME_WAIT,      // ustálení po otevření
    PP_PUSH,             // tlačení, detektor běží
    PP_REFILL_CLOSE,     // stříkačka prázdná: pacient se zavírá, pak doplnění
    PP_STOPPED,          // kritická hladina: pacient se zavírá (povel už dán)
    PP_VENT,             // odtlakování lahvičky V<->F
    PP_VIAL_WAIT,        // lahvička chybí: čeká se na obsluhu (Enter)
    PP_FINAL_VALVE,      // konec procedury: vzduch S<->F (lahvička zaslepena)
    PP_FINAL_FILL,       // konec procedury: stříkačka se plní na plný objem
    PP_MEASURE,          // měřicí pauza: obsluha změří výšku hladiny (Enter)
    PP_AFTER_VENT        // po odtlakování: roztok, nebo konec procedury
};

// ============================================================
//  Inicializace
// ============================================================

void PumpController::begin() {
    Serial.begin(BAUD_RATE);
    logInit();
    logEvent(LOG_BOOT);
    printDetectConfig();
    Wire.begin();
    // 100 kHz (standardní režim) - spolehlivější než 400 kHz na nepájeném
    // propojení (drátové propojky, prototyp). Až bude I2C sběrnice
    // pevně spojená (pájka/kvalitní konektory), lze zkusit zpět 400000UL.
    Wire.setClock(100000UL);

    // Motory zůstávají DISABLED až do stisku START (viz handleSetVolume) –
    // před tím se lahvička a stříkačky teprve osazují ručně.
    pinMode(PIN_STEPPER_EN, OUTPUT);
    digitalWrite(PIN_STEPPER_EN, STEPPER_DISABLED_LEVEL);

    loadValveAngles();
    servoTimerInit();
    // KRITICKÉ: ventily ihned do pracovních poloh – NE servo 0 stupňů!
    // Instalační pořadí: obsluha nejprve osadí OBA ventily a OBĚ stříkačky,
    // lahvička s jehlami přichází na řadu až jako úplně poslední krok. V
    // lahvičce proto nikdy nemůže vzniknout přetlak ani podtlak - připojuje
    // se jehlami do systému, který je už mechanicky hotový a otevřený do
    // atmosféry. Pacientský ventil zůstává v izolační poloze (bezpečnost
    // vůči pacientovi platí bez ohledu na pořadí instalace); vzduchový
    // ventil může rovnou sedět v poloze, kterou stejně potřebuje jako
    // první (S<->F, vyvětrání stříkačky) - žádný samostatný "purge" krok
    // navíc už není potřeba.
    patientValve_.begin(PIN_SERVO_PATIENT, angles_.patientIsolate);
    airValve_.begin(PIN_SERVO_AIR, angles_.airSyrToFilter);
    logEvent(LOG_VALVES_SAFE);

    float airStepsPerMl = STEPS_PER_MM / AIR_SYR_ML_PER_MM;
    float salStepsPerMl = STEPS_PER_MM / SAL_SYR_ML_PER_MM;
    airSyr_.begin(PIN_AIR_STEP, PIN_AIR_DIR, airStepsPerMl,
                  (uint32_t)(FLOW_S_PER_ML * 1000000.0f / airStepsPerMl),
                  AIR_DIR_PUSH_LEVEL);
    salSyr_.begin(PIN_SAL_STEP, PIN_SAL_DIR, salStepsPerMl,
                  (uint32_t)(FLOW_S_PER_ML * 1000000.0f / salStepsPerMl),
                  SAL_DIR_PUSH_LEVEL);

    if (!cap_.begin()) {
        Serial.println(FP(S_FDC_NONE));
    }
    press_.begin();
    disp_.begin();
    kb_.begin();
    enc_.begin();
    ser_.begin();
    changeState(ST_INIT);
}

// Načtení úhlů ventilů z EEPROM; při prvním spuštění se uloží výchozí.
void PumpController::loadValveAngles() {
    if (EEPROM.read(EEPROM_ADDR_VALID_FLAG) == EEPROM_MAGIC_VALUE) {
        angles_.patientOpen     = EEPROM.read(EEPROM_ADDR_PATIENT_OPEN);
        angles_.patientIsolate  = EEPROM.read(EEPROM_ADDR_PATIENT_ISOLATE);
        angles_.airSyrToVial    = EEPROM.read(EEPROM_ADDR_AIR_SYR_TO_VIAL);
        angles_.airSyrToFilter  = EEPROM.read(EEPROM_ADDR_AIR_SYR_TO_FILT);
        angles_.airVialToFilter = EEPROM.read(EEPROM_ADDR_AIR_VIAL_TO_FILT);
    } else {
        angles_.patientOpen     = PATIENT_VALVE_OPEN_DEFAULT;
        angles_.patientIsolate  = PATIENT_VALVE_ISOLATE_DEFAULT;
        angles_.airSyrToVial    = AIR_VALVE_SYRINGE_TO_VIAL_DEFAULT;
        angles_.airSyrToFilter  = AIR_VALVE_SYRINGE_TO_FILTER_DEFAULT;
        angles_.airVialToFilter = AIR_VALVE_VIAL_TO_FILTER_DEFAULT;
        EEPROM.update(EEPROM_ADDR_PATIENT_OPEN, angles_.patientOpen);
        EEPROM.update(EEPROM_ADDR_PATIENT_ISOLATE, angles_.patientIsolate);
        EEPROM.update(EEPROM_ADDR_AIR_SYR_TO_VIAL, angles_.airSyrToVial);
        EEPROM.update(EEPROM_ADDR_AIR_SYR_TO_FILT, angles_.airSyrToFilter);
        EEPROM.update(EEPROM_ADDR_AIR_VIAL_TO_FILT, angles_.airVialToFilter);
        EEPROM.update(EEPROM_ADDR_VALID_FLAG, EEPROM_MAGIC_VALUE);
    }
}

// Texty posledního řádku OLED (pořadí = enum Activity)
static const char ACT_T0[]  PROGMEM = "";
static const char ACT_T1[]  PROGMEM = "valve move";
static const char ACT_T2[]  PROGMEM = "calibration";
static const char ACT_T3[]  PROGMEM = "level check";
static const char ACT_T4[]  PROGMEM = "pressurization";
static const char ACT_T5[]  PROGMEM = "air push";
static const char ACT_T6[]  PROGMEM = "air intake";
static const char ACT_T7[]  PROGMEM = "pressure equal";
static const char ACT_T8[]  PROGMEM = "physio push";
static const char ACT_T9[]  PROGMEM = "settling";
static const char ACT_T10[] PROGMEM = "waiting for user";
static const char ACT_T11[] PROGMEM = "paused";
static const char ACT_T12[] PROGMEM = "STOP";
static const char ACT_T13[] PROGMEM = "error";
static const char ACT_T14[] PROGMEM = "air alarm";
static const char ACT_T15[] PROGMEM = "complete";
static const char *const ACT_TEXTS[ACT_COUNT] PROGMEM = {
    ACT_T0, ACT_T1, ACT_T2, ACT_T3, ACT_T4, ACT_T5, ACT_T6, ACT_T7,
    ACT_T8, ACT_T9, ACT_T10, ACT_T11, ACT_T12, ACT_T13, ACT_T14, ACT_T15
};

// ============================================================
//  Hlavní smyčka
// ============================================================

void PumpController::update() {
    airSyr_.update();
    salSyr_.update();
    updateIndicator();
    cap_.update();
    sampleFresh_ = cap_.takeSample();
    press_.update();
    kb_.update();
    enc_.update();
    ser_.update();
    if (ser_.takeStepToggle()) {
        stepMode_ = !stepMode_;
        Serial.println(stepMode_ ? F("# Krokovani ZAP")
                                 : F("# Krokovani VYP"));
    }
    if (ser_.takeStatus()) {
        printStatus();
    }
    handleGlobalKeys();
    serviceLevel();
    logSample();
    // Během dávky roztoku se senzor nepoužívá - porucha se ohlásí až
    // v dalším kroku (motor roztoku dojede, dávka zůstane celá).
    if (cap_.frozen() && state_ >= ST_CALIBRATING && state_ <= ST_PAUSED
            && state_ != ST_COMPLETE && state_ != ST_P1_ADD_SALINE
            && state_ != ST_ITER_ADD_SALINE) {
        sensorFault();
    }

    if (stepWait_ && state_ != ST_PAUSED) {
        // Krokovací režim: krok procesu začne až po Enteru. Čeká se jen
        // mezi kroky (pacient izolován, motory stojí).
        if (!takeConfirm()) {
            refreshDisplay();
            return;
        }
        stepWait_ = false;
    }

    switch (state_) {
        case ST_INIT:            handleInit();            break;
        case ST_WAIT_READY:      handleWaitReady();       break;
        case ST_CALIBRATING:     handleCalibrating();     break;
        case ST_P1_PUSH_AIR:     handlePushAir(true);     break;
        case ST_P1_EQUALIZE:     handleEqualize(true);    break;
        case ST_P1_FILL_AIR:     handleFillAir(true);     break;
        case ST_P1_ADD_SALINE:   handleAddSaline();       break;
        case ST_ITER_EQUALIZE:   handleEqualize(false);   break;
        case ST_ITER_FILL_AIR:   handleFillAir(false);    break;
        case ST_ITER_PUSH_AIR:   handlePushAir(false);    break;
        case ST_ITER_ADD_SALINE: handleAddSaline();       break;
        case ST_PAUSED:          handlePaused();          break;
        case ST_ERROR:           handleError();           break;
        default:                 break;   // terminální stavy: nic
    }
    refreshDisplay();
}

// ============================================================
//  Pomocné funkce
// ============================================================

void PumpController::changeState(State s) {
    State prev = state_;
    state_ = s;
    phase_ = 0;
    phaseT_ = millis();
    dispDirty_ = true;
    promptShown_ = false;
    stepWait_ = false;
    switch (s) {
        case ST_COMPLETE:         setActivity(ACT_COMPLETE);  break;
        case ST_EMERGENCY_STOP:   setActivity(ACT_STOP);      break;
        case ST_ALARM_EXCESS_AIR: setActivity(ACT_AIR_ALARM); break;
        case ST_ERROR:            setActivity(ACT_ERROR);     break;
        default: break;
    }
    announceState(prev);
}

// Vypíše, do jakého kroku systém přechází. V krokovacím režimu se mezi
// dvěma kroky procesu čeká na Enter (stepWait_, viz update()).
void PumpController::announceState(State prev) {
    const char *desc = NULL;
    switch (state_) {
        case ST_P1_PUSH_AIR:
        case ST_ITER_PUSH_AIR:   desc = pushResume_ ? SD_RESUME : SD_PUSH; break;
        case ST_P1_EQUALIZE:
        case ST_ITER_EQUALIZE:   desc = SD_EQUALIZE; break;
        case ST_P1_FILL_AIR:
        case ST_ITER_FILL_AIR:   desc = SD_FILL; break;
        case ST_P1_ADD_SALINE:
        case ST_ITER_ADD_SALINE: desc = SD_SALINE; break;
        default: break;
    }
    if (desc == NULL) {
        char buf[22];
        strncpy_P(buf, (const char *)pgm_read_ptr(&STATE_NAMES[state_]), sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';
        Serial.print(F("# ===== "));
        Serial.println(buf);
        return;
    }
    // Doplnění vzduchu uprostřed tlačení (pushResume_) běží bez potvrzení -
    // lahvička je pod tlakem, čekat nemá smysl.
    if (stepMode_ && isProcessState(prev) && !pushResume_) {
        stepWait_ = true;
        setActivity(ACT_WAIT_USER);
        ser_.flush();
        Serial.print(F(">>> "));
        sayTag();
        Serial.print(F("Dalsi krok: "));
        Serial.print((const __FlashStringHelper *)desc);
        Serial.print('.');
        Serial.println(FP(S_ENTER));
    } else {
        sayPrefix();
        Serial.print(F("===== "));
        Serial.println((const __FlashStringHelper *)desc);
    }
}

void PumpController::sayPrefix() {
    Serial.print(F("# "));
    sayTag();
}

void PumpController::sayTag() {
    if (iter_ == 0) {
        Serial.print(preDone_ ? F("[Faze 1b] ") : F("[Faze 1a] "));
    } else if (iter_ > ITER_COUNT) {
        Serial.print(F("[Zaverecne vytlaceni] "));
    } else {
        Serial.print(F("[Iterace "));
        Serial.print(iter_);
        Serial.print('/');
        Serial.print((uint8_t)ITER_COUNT);
        Serial.print(F("] "));
    }
}

bool PumpController::takeConfirm() {
    bool a = ser_.takeConfirm();
    bool b = kb_.pressed(KEY_START);
    return a || b;
}

// Výzva obsluze: vypíše se jednou, pak se čeká na Enter (nebo START).
bool PumpController::confirmed(const __FlashStringHelper *prompt) {
    if (!promptShown_) {
        if (activity_ < ACT_PAUSED) {    // chybu / alarm na displeji nepřepsat
            setActivity(ACT_WAIT_USER);
        }
        ser_.flush();
        Serial.print(F(">>> "));
        Serial.print(prompt);
        Serial.println(FP(S_ENTER));
        promptShown_ = true;
    }
    if (takeConfirm()) {
        promptShown_ = false;
        return true;
    }
    return false;
}

void PumpController::printStatus() {
    char buf[22];
    strncpy_P(buf, (const char *)pgm_read_ptr(&STATE_NAMES[state_]), sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    Serial.print(F("# STAV: ")); Serial.print(buf);
    Serial.print(F(" (stav ")); Serial.print((uint8_t)state_);
    Serial.print(F(", krok ")); Serial.print(phase_);
    Serial.print(F(")  iterace ")); Serial.print(iter_);
    Serial.print('/'); Serial.println((uint8_t)ITER_COUNT);
    Serial.print('#');
    sayVal(FP(S_AIR_SYR), airMl_, 1);
    sayVal(F(" ml, roztok "), salMl_, 1);
    Serial.println(F(" ml"));
    sayVal(F("#   C1="), cap_.lowerPf(), 3);
    sayVal(F(" C3="), cap_.upperPf(), 3);
    sayVal(F(" pF  suche C1="), cap_.dryLower(), 3);
    sayVal(F(" C3="), cap_.dryUpper(), 3);
    Serial.print(F("  detekce ")); Serial.print(lvlFeed_ ? F("BEZI") : F("stoji"));
    Serial.print(F("  krokovani ")); Serial.println(stepMode_ ? F("ZAP") : F("VYP"));
    printPressure();
}

void PumpController::safeValves() {
    lvlFeed_ = false;                    // pacient izolován - konec vzorků detektoru
    patientValve_.moveTo(angles_.patientIsolate);
    airValve_.moveTo(angles_.airVialToFilter);
}

// Volá se právě jednou při stisku START (viz handleSetVolume) – od tohoto
// okamžiku musí motory držet i za PAUSE, povoleny zůstávají po celý proces.
void PumpController::enableSteppers() {
    digitalWrite(PIN_STEPPER_EN, STEPPER_ENABLED_LEVEL);
}

// Doplňková HW pojistka: fyzicky odpojí výstupy obou driverů (vysoká
// impedance), i kdyby v kroku motoru zůstala chyba v generování pulzů.
// Platí jen pro dokončení procesu nebo STOP/ALARM/ERROR (viz volání).
void PumpController::disableSteppers() {
    digitalWrite(PIN_STEPPER_EN, STEPPER_DISABLED_LEVEL);
}

// Náplň lahvičky - ovlivní jen zobrazení residual, ne řízení.
void PumpController::setVial(float ml) {
    vialMl_ = ml;
    dispDirty_ = true;
}

bool PumpController::valvesSettled() const {
    return patientValve_.settled() && airValve_.settled();
}

bool PumpController::inputPressed(Key k) {
    bool a = kb_.pressed(k);
    bool b = ser_.pressed(k);
    return a || b;
}

// STOP a PAUSE/PLAY fungují globálně nezávisle na stavu.
void PumpController::handleGlobalKeys() {
    if (inputPressed(KEY_STOP)) {
        if (state_ != ST_EMERGENCY_STOP && state_ != ST_ALARM_EXCESS_AIR) {
            airSyr_.stop();
            salSyr_.stop();
            safeValves();
            disableSteppers();
            logEvent(LOG_EMERGENCY_STOP);
            changeState(ST_EMERGENCY_STOP);
        }
        return;
    }
    if (inputPressed(KEY_PAUSE)) {
        if (state_ == ST_PAUSED) {
            resumeSystem();
        } else if (state_ >= ST_P1_PUSH_AIR && state_ <= ST_ITER_ADD_SALINE) {
            pauseSystem();
        }
    }
}

void PumpController::pauseSystem() {
    savedState_ = state_;
    savedPhase_ = phase_;
    airSyr_.pause();
    salSyr_.pause();
    // Ventily zůstávají v aktuální poloze – PAUSE pokračuje ve stejném kroku
    savedActivity_ = activity_;
    setActivity(ACT_PAUSED);
    logEvent(LOG_PAUSED);
    Serial.println(F(">>> PAUZA: p = dal, x = STOP"));
    state_ = ST_PAUSED;
    dispDirty_ = true;
}

void PumpController::resumeSystem() {
    state_ = savedState_;
    phase_ = savedPhase_;
    phaseT_ = millis();
    airSyr_.resume();
    salSyr_.resume();
    setActivity(savedActivity_);
    logEvent(LOG_RESUMED);
    dispDirty_ = true;
}

// Spustí tlačení vzduchu – celý obsah stříkačky. Tlačení ukončí detekce
// kapacity; dojde-li vzduch dřív, stříkačka se doplní. Objem vzduchu
// o hladině nic neříká (stlačitelnost, tlak v systému a u pacienta).
void PumpController::startAirPush() {
    setActivity(ACT_AIR_PUSH);
    float pushable = airMl_;
    sayPrefix();
    Serial.print(F("Tlaceni, ve strikacce "));
    Serial.print(pushable, 1);
    Serial.println(F(" ml"));
    logEvent(LOG_AIR_PUSH);
    dispDirty_ = true;
    refreshDisplay();                    // překreslit, dokud motor stojí
    airSyr_.startMove(pushable, true);
    pushActive_ = true;
}

// Po skončení pohybu vzduchové stříkačky aktualizuje obsah stříkačky –
// slouží jen k tomu, aby nasátí nikdy nepřekročilo její kapacitu.
void PumpController::finishAirMove(bool push) {
    float moved = airSyr_.movedMl();
    if (push) {
        pushActive_ = false;
        airMl_ -= moved;
    } else {
        airMl_ += moved;
    }
    if (airMl_ < 0.0f) {
        airMl_ = 0.0f;
    }
    if (airMl_ > VOL_AIR_SYRINGE_MAX_ML) {
        airMl_ = VOL_AIR_SYRINGE_MAX_ML;
    }
}

// Zápis vzorku ve formátu sketche level_stop (cyklus;t_ms;faze;vzduch;C1;C2;C3),
// aby se běh dal přehrát (replay.cpp, lmode). Fáze: 'w' tlačení a 'p' pacient
// otevřen bez motoru (detektor dostává vzorky), 'k' klid před tlačením,
// 'r' předtlak, 'e' ostatní (ventily, doplnění). Místo C2 (svislá elektroda
// odebrána) tlak v kPa; bez tlakového modulu "nan".
void PumpController::logSample() {
    if (!SAMPLE_LOG || !sampleFresh_ || logCycle_ == 0) {
        return;
    }
    bool push = state_ == ST_P1_PUSH_AIR || state_ == ST_ITER_PUSH_AIR
             || (state_ == ST_PAUSED && (savedState_ == ST_P1_PUSH_AIR || savedState_ == ST_ITER_PUSH_AIR));
    if (!push) {
        return;
    }
    char ph = lvlFeed_ ? (pushActive_ ? 'w' : 'p')
            : (phase_ == PP_REST ? 'k' : (phase_ == PP_PRECOMP ? 'r' : 'e'));
    float air = airMl_ - (pushActive_ ? airSyr_.movedMl() : 0.0f);
    Serial.print(logCycle_); Serial.print(';');
    Serial.print(millis() - logT0_); Serial.print(';');
    Serial.print(ph); Serial.print(';');
    Serial.print(air, 2); Serial.print(F(";"));
    Serial.print(cap_.lowerPf(), 4); Serial.print(';');
    if (press_.present()) {
        Serial.print(press_.kPa(), 2);
    } else {
        Serial.print(F("nan"));
    }
    Serial.print(';');
    Serial.println(cap_.upperPf(), 4);
}

// Tlak vůči nule z kalibrace a surová hodnota (saturace, ověření měřítka).
void PumpController::printPressure() {
    if (!press_.present()) {
        // DOUT=1 trvale: bez napájení / OUT nepřipojen / prohozené SCK-OUT;
        // DOUT=0 trvale: OUT zkratován na GND
        Serial.print(F("# tlak: modul neodpovida, DOUT="));
        Serial.println(press_.doutHigh() ? '1' : '0');
        return;
    }
    sayVal(F("# tlak "), press_.kPa(), 2);
    sayVal(F(" kPa raw "), (float)press_.raw(), 0);   // saturace = +-8388607
    Serial.println();
}

// Detektor dostává vzorky jen s otevřeným pacientem - i v pauze, protože
// hladina se může hýbat i se stojícím motorem (zbytkový přetlak).
void PumpController::serviceLevel() {
    if (!lvlFeed_ || !sampleFresh_) {
        return;
    }
    // Detektor dostává PŘÍSPĚVEK KAPALINY (hodnota - suchá z kalibrace):
    // podíly pak nezávisí na zisku (náplň, inkoust, stínění), suchý základ
    // kabelu je nevychyluje.
    LevelResult r = lvl_.feed(cap_.lowerPf() - cap_.dryLower(),
                              cap_.upperPf() - cap_.dryUpper());
    uint8_t fit = lvl_.fitFlags();
    if (fit & ~fitLogged_) {
        fitLogged_ |= fit;
        sayPrefix();                     // jen informace, nezastavuje
        Serial.print(F("Mimo sablonu "));   // příznaky LVL_FIT_* (level_detector.h)
        Serial.println(fit);
    }
    if (r != LVL_NONE) {
        onLevelResult(r);
    }
}

// Zastavení: motor stojí a pacient se zavírá OKAMŽITĚ (bez čekání na
// dotečení - test 2), teprve potom se lahvička odtlakuje (PP_STOPPED).
void PumpController::onLevelResult(LevelResult r) {
    airSyr_.stop();
    if (pushActive_) {
        finishAirMove(true);
    }
    lvlFeed_ = false;
    pushResume_ = false;
    patientValve_.moveTo(angles_.patientIsolate);
    if (state_ == ST_PAUSED) {           // zastavení přišlo v pauze
        state_ = savedState_;
        salSyr_.resume();
    }
    sayPrefix();
    switch (r) {
        case LVL_PRE_STOP:      Serial.print(F("PREDVYTLACENI hotovo")); break;
        case LVL_STOP_RESUME:   Serial.print(F("KRITICKA HLADINA (po doplneni)")); break;
        case LVL_STOP_RATIO:    Serial.print(F("KRITICKA HLADINA (podil)")); break;
        case LVL_STOP_TEMPLATE: Serial.print(F("KRITICKA HLADINA (sablona)")); break;
        case LVL_STOP_PEAK:     Serial.print(F("KRITICKA HLADINA (vrchol)")); break;
        default:                Serial.print(F("*** SKOK C1 - porucha")); break;
    }
    Serial.println(F(" - pacient UZAVREN"));
    sayVal(F("#   kapalina L1="), lvl_.winC1(), 3);
    sayVal(F(" L3="), lvl_.winC3(), 3);
    sayVal(F(" pF  L3/L1="), lvl_.winC3() / lvl_.winC1(), 3);
    if (lvl_.maxC3() > 0.0f) {           // maximum existuje až s plným oknem
        sayVal(F("  L3/max="), lvl_.winC3() / lvl_.maxC3(), 3);
    }
    sayVal(FP(S_AIR_SYR), airMl_, 1);
    Serial.println(F(" ml"));
    if (r == LVL_FAULT_STEP) {
        logEvent(LOG_LEVEL_FAULT);
        enterError(false);
        return;
    }
    phase_ = PP_STOPPED;
    setActivity(ACT_EQUALIZE);           // odtlakování lahvičky
    if (r == LVL_PRE_STOP) {
        // Fáze 1a hotova: odtlakovat, vyrovnat, nasát plnou stříkačku
        // a dotlačit (Fáze 1b) - doplnění vzduchu nepadne těsně před práh.
        preDone_ = true;
        preVent_ = true;
        return;
    }
    logEvent(LOG_CRITICAL_LEVEL);
    pushesDone_++;                       // jen pro zobrazení residual
    dispDirty_ = true;
}

void PumpController::sensorFault() {
    Serial.println(cap_.present() ? F("# *** FDC1004 nemeri - konektory")
                                  : FP(S_FDC_NONE));
    logEvent(LOG_SENSOR_FAULT);
    enterError(true);
}

// Chyba za běhu: motory stojí (ENABLED - drží polohu), pacient izolován,
// lahvička odtlakována (V<->F). Obsluha problém odstraní a Enterem
// pokračuje: tlačení se zopakuje od vyrovnání a nasátí, s kontrolou
// lahvičky v klidu. Bilance vzduchu se dopočte z ujeté dráhy.
void PumpController::enterError(bool sensor) {
    bool airMoving = !airSyr_.idle();
    airSyr_.stop();
    salSyr_.stop();
    if (pushActive_) {
        finishAirMove(true);
    } else if (airMoving) {
        finishAirMove(false);            // přerušené nasávání
    }
    lvlFeed_ = false;
    pushResume_ = false;
    preVent_ = false;                    // po předstopu: pokračuje se Fází 1b
    safeValves();
    State s = (state_ == ST_PAUSED) ? savedState_ : state_;
    if (s == ST_CALIBRATING) {
        errResume_ = ST_CALIBRATING;
    } else if (s >= ST_P1_PUSH_AIR && s <= ST_P1_FILL_AIR) {
        errResume_ = ST_P1_EQUALIZE;
    } else if (s >= ST_ITER_EQUALIZE && s <= ST_ITER_PUSH_AIR) {
        errResume_ = ST_ITER_EQUALIZE;
    } else {
        errResume_ = ST_ERROR;           // nelze pokračovat
    }
    errSensor_ = sensor;
    changeState(ST_ERROR);
}

void PumpController::handleError() {
    if (errResume_ == ST_ERROR || !valvesSettled()) {
        return;
    }
    if (!confirmed(F("CHYBA, pacient UZAVREN. Zkontroluj studnu a konektory."))) {
        return;
    }
    if (errSensor_ && !cap_.begin()) {   // motory stojí, pacient izolován
        Serial.println(F("# *** FDC1004 stale nemeri"));
        return;                          // výzva se zopakuje
    }
    retryPush_ = (errResume_ != ST_CALIBRATING);
    Serial.println(F("# Pokracovani po chybe"));
    changeState(errResume_);
}

// Předtlak: plyn v systému (prázdná lahvička = nejvíc plynu, konzervativní
// směr) krát poměr nejhoršího tlaku v hadičce k nízkému tlaku okolí.
float PumpController::precompMl() const {
    return (PRECOMP_ML < airMl_) ? PRECOMP_ML : airMl_;
}

// Klid před tlačením (lahvička uzavřená, pacient izolován): lahvička musí
// být na místě (prstence nad suchou hodnotou) a hladina nad horním
// prstencem (C3/C1). Chybějící lahvička se čeká - obsluha ji teprve
// vkládá (vkládá se až po kalibraci).
void PumpController::restStartCheck() {
    if (sampleFresh_) {
        restSumC1_ += cap_.lowerPf();
        restSumC3_ += cap_.upperPf();
        restN_++;
    }
    if (millis() - phaseT_ < LVL_REST_MS || restN_ == 0) {
        return;
    }
    float c1 = restSumC1_ / restN_;
    float c3 = restSumC3_ / restN_;
    restSumC1_ = restSumC3_ = 0.0f;
    restN_ = 0;
    phaseT_ = millis();
    sayPrefix();
    sayVal(F("Klid: C1="), c1, 3);
    sayVal(F(" C3="), c3, 3);
    float l1 = c1 - cap_.dryLower();     // příspěvek kapaliny
    float l3 = c3 - cap_.dryUpper();
    sayVal(F(" pF, kapalina L1="), l1, 2);
    sayVal(F(" L3="), l3, 2);
    Serial.print(F(", L3/L1=")); Serial.println(l3 / l1, 3);
    bool vial = l1 >= LVL_VIAL_MIN_PF && l3 >= LVL_VIAL_MIN_PF;
    if (!vial) {
        logEvent(LOG_VIAL_MISSING);
        phase_ = PP_VIAL_WAIT;           // obsluha vloží lahvičku, pak znovu klid
        return;
    }
    if (retryPush_) {
        // Po přerušeném tlačení může být hladina už pod horním prstencem -
        // podíl se hlídá od začátku tlačení, start 0,60 tu neplatí.
        retryPush_ = false;
        if (l3 <= LVL_STOP_Q_MAX * l1) {
            sayPrefix();
            Serial.println(F("Hladina uz kriticka - bez tlaceni"));
            logEvent(LOG_CRITICAL_LEVEL);
            pushesDone_++;
            setActivity(ACT_EQUALIZE);
            phase_ = PP_STOPPED;         // odtlakování, měření, roztok
            return;
        }
    } else if (l3 < LVL_START_Q_MIN * l1) {
        sayPrefix();
        Serial.print(F("Hladina POD prstencem (L3/L1<"));
        Serial.print(LVL_START_Q_MIN, 2);
        Serial.println(F(")"));
        logEvent(LOG_LEVEL_LOW);
        enterError(false);
        return;
    }
    float pre = precompMl();
    sayPrefix();
    Serial.print(F("Predtlak "));
    Serial.print(pre, 2);
    Serial.println(F(" ml (pacient uzavren)"));
    setActivity(ACT_PRESSURIZE);
    logEvent(LOG_PRECOMPRESS);
    airSyr_.startMove(pre, true, PRECOMP_SPEED_FACTOR);
    pushActive_ = true;
    phase_ = PP_PRECOMP;
}

// ============================================================
//  Obsluhy stavů – příprava
// ============================================================

void PumpController::handleInit() {
    if (!valvesSettled()) {
        setActivity(ACT_VALVE);
        return;
    }
    if (confirmed(F("PRIPRAVA: ventily, strikacky (vzduch 10 ml), studna PRAZDNA."))) {
        logEvent(LOG_WAIT_READY);
        changeState(ST_WAIT_READY);
    }
}

// START (Enter) spustí kalibraci. Objem lahvičky se nezadává - na řízení
// nemá vliv (tlačení ukončuje detekce hladiny, dávky roztoku jsou pevné).
void PumpController::handleWaitReady() {
    if (confirmed(F("KALIBRACE, studna PRAZDNA."))) {
        enableSteppers();             // od START platí ENABLED po celý proces (i PAUSE)
        logEvent(LOG_CALIBRATING);
        changeState(ST_CALIBRATING);
    }
}

// Kalibrace = suché hodnoty prstenců v prázdné studně. Lahvička se vkládá
// až potom (vzduchová stříkačka sedí v S<->F už od zapnutí).
void PumpController::handleCalibrating() {
    if (phase_ == 0) {
        if (!cap_.present()) {
            sensorFault();
            return;
        }
        setActivity(ACT_CALIB);
        Serial.print(F("# Kalibrace "));
        Serial.print(CALIBRATION_MS / 1000);
        Serial.println(F(" s, nesahat"));
        cap_.startCalibration();
        press_.startTare();              // lahvička ještě není: jehla v atmosféře
        phase_ = 1;
    } else if (phase_ == 1) {
        if (!cap_.calibrating()) {
            logEvent(LOG_CALIB_DONE);
            sayVal(F("# suche hodnoty: C1="), cap_.dryLower(), 3);
            sayVal(F(" C3="), cap_.dryUpper(), 3);
            Serial.println(F(" pF"));
            press_.finishTare();
            printPressure();
            phase_ = 2;
        }
    } else {
        if (inputPressed(KEY_10ML)) {
            setVial(DISP_VIAL_ML);
        } else if (inputPressed(KEY_20ML)) {
            setVial(DISP_VIAL_ML_LARGE);
        }
        if (confirmed(F("VLOZ LAHVICKU, napln 10 nebo 25 + Enter."))) {
            int16_t n = ser_.takeNumber();
            if (n == (int16_t)DISP_VIAL_ML_LARGE) {
                setVial(DISP_VIAL_ML_LARGE);
            } else if (n == (int16_t)DISP_VIAL_ML) {
                setVial(DISP_VIAL_ML);
            }
            if (vialMl_ <= 0.0f) {       // volba je povinná - výzva se zopakuje
                Serial.println(F("# *** Napis 10 nebo 25"));
                return;
            }
            Serial.print(F("# Napln lahvicky "));
            Serial.print(vialMl_, 0);
            Serial.println(F(" ml"));
            changeState(ST_P1_PUSH_AIR);
        }
    }
}

// ============================================================
//  Obsluhy stavů – aplikační proces
// ============================================================

// Tlačení vzduchu do lahvičky (Fáze 1 i iterace – shodná logika).
// Postup převzatý ze sketche tools/level_stop (testy 9-12): klid s
// kontrolou -> předtlak -> otevření pacienta -> tlačení do zastavení
// detektorem. Stříkačka se doplňuje BEZ odvzdušnění lahvičky (vzduchový
// ventil S<->F zaslepí rameno lahvičky) a detektor si drží stav.
void PumpController::handlePushAir(bool phase1) {
    switch (phase_) {
        case PP_AIR_VALVE:
            setActivity(ACT_VALVE);
            logEvent(LOG_VALVE_AIR_MOVE);
            airValve_.moveTo(angles_.airSyrToVial);
            phase_ = PP_AIR_SETTLE;
            break;
        case PP_AIR_SETTLE:
            if (airValve_.settled()) {
                phaseT_ = millis();
                phase_ = PP_VALVE_WAIT;
            }
            break;
        case PP_VALVE_WAIT:              // ventil dojel - bez další prodlevy
            phaseT_ = millis();
            if (pushResume_) {           // po doplnění vzduchu: rovnou otevřít
                logEvent(LOG_VALVE_PATIENT_MOVE);
                patientValve_.moveTo(angles_.patientOpen);
                phase_ = PP_RESUME_OPEN;
            } else {
                restSumC1_ = restSumC3_ = 0.0f;
                restN_ = 0;
                setActivity(ACT_LEVEL_CHECK);
                logCycle_++;             // nové tlačení = nový cyklus v zápisu vzorků
                logT0_ = millis();
                sayPrefix();
                Serial.println(F("Klid: kontrola lahvicky"));
                phase_ = PP_REST;
            }
            break;
        case PP_REST:
            restStartCheck();
            break;
        case PP_VIAL_WAIT:
            if (confirmed(F("Lahvicka CHYBI - vloz ji."))) {
                setActivity(ACT_LEVEL_CHECK);
                restSumC1_ = restSumC3_ = 0.0f;
                restN_ = 0;
                phaseT_ = millis();
                phase_ = PP_REST;
            }
            break;
        case PP_PRECOMP:
            if (airSyr_.idle()) {
                finishAirMove(true);
                phaseT_ = millis();
                phase_ = PP_PRECOMP_SETTLE;
            }
            break;
        case PP_PRECOMP_SETTLE:          // předtlak hotov - hned otevřít pacienta
            {
                // Detektor běží od povelu k otevření (jako ve sketchi) -
                // přebytek předtlaku teče k pacientovi hned.
                lvl_.reset();
                lvl_.setPreStop(phase1 && !preDone_);
                setActivity(ACT_AIR_PUSH);       // pacient se otevírá, detekce běží
                fitLogged_ = 0;
                refills_ = 0;
                logEvent(LOG_VALVE_PATIENT_MOVE);
                patientValve_.moveTo(angles_.patientOpen);
                lvlFeed_ = true;
                sayPrefix();
                Serial.println(F("Pacient OTEVREN, detekce"));
                phaseT_ = millis();
                phase_ = PP_OPEN_WAIT;
            }
            break;
        case PP_OPEN_WAIT:               // tlačit hned po dojezdu ventilu
            if (patientValve_.settled()) {
                startAirPush();
                phase_ = PP_PUSH;
            }
            break;
        case PP_RESUME_OPEN:
            if (patientValve_.settled()) {
                phaseT_ = millis();
                phase_ = PP_RESUME_WAIT;
            }
            break;
        case PP_RESUME_WAIT:
            if (millis() - phaseT_ >= LVL_RESUME_SETTLE_MS) {
                pushResume_ = false;
                lvl_.flowBreak();
                lvlFeed_ = true;
                sayPrefix();
                Serial.println(F("Pacient znovu OTEVREN"));
                startAirPush();
                phase_ = PP_PUSH;
            }
            break;
        case PP_PUSH:                    // zastavení řeší serviceLevel()
            if (airSyr_.idle()) {        // stříkačka prázdná – doplnit
                finishAirMove(true);
                refills_++;
                uint8_t maxRefills = (phase1 && !preDone_) ? MAX_AIR_REFILLS_P1A : MAX_AIR_REFILLS;
                if (refills_ > maxRefills) {
                    // Motory zůstávají ENABLED (drží polohu) - DISABLE je
                    // vyhrazeno jen pro ST_COMPLETE a ST_EMERGENCY_STOP.
                    safeValves();
                    Serial.println(F("# *** Limit doplneni vzduchu"));
                    logEvent(LOG_ALARM_EXCESS_AIR);
                    changeState(ST_ALARM_EXCESS_AIR);
                } else {
                    // Pacient se zavírá JAKO PRVNÍ, lahvička zůstává pod
                    // tlakem (bez odvzdušnění), detektor si drží stav.
                    lvlFeed_ = false;
                    lvl_.flowBreak();
                    sayPrefix();
                    Serial.print(F("Vzduch dosel, pacient UZAVREN, doplneni "));
                    Serial.print(refills_); Serial.print('/'); Serial.print(maxRefills);
                    Serial.println(F(" (lahvicka pod tlakem)"));
                    setActivity(ACT_VALVE);
                    logEvent(LOG_VALVE_PATIENT_MOVE);
                    patientValve_.moveTo(angles_.patientIsolate);
                    pushResume_ = true;
                    phase_ = PP_REFILL_CLOSE;
                }
            }
            break;
        case PP_REFILL_CLOSE:
            if (patientValve_.settled()) {
                changeState(phase1 ? ST_P1_FILL_AIR : ST_ITER_FILL_AIR);
            }
            break;
        case PP_STOPPED:                 // pacient už zavřen - odtlakovat lahvičku
            if (patientValve_.settled()) {
                sayPrefix();
                Serial.println(F("Odtlakovani lahvicky (V-F)"));
                logEvent(LOG_VALVE_AIR_MOVE);
                airValve_.moveTo(angles_.airVialToFilter);
                phase_ = PP_VENT;
            }
            break;
        case PP_FINAL_VALVE:
        case PP_FINAL_FILL:
            finalAirFill();
            break;
        case PP_VENT:
            if (airValve_.settled()) {
                phase_ = (LEVEL_MEASURE_PAUSE && !preVent_) ? PP_MEASURE : PP_AFTER_VENT;
            }
            break;
        case PP_MEASURE:                 // pacient izolován, lahvička odtlakována
            if (confirmed(F("ZMER vysku hladiny v mm."))) {
                phase_ = PP_AFTER_VENT;
            }
            break;
        case PP_AFTER_VENT:
            {
                if (preVent_) {
                    // Fáze 1b od vyrovnání - start jako po přerušení (hladina
                    // je už pod plató, kontrola L3/L1 >= 0,60 neplatí)
                    preVent_ = false;
                    retryPush_ = true;
                    changeState(ST_P1_EQUALIZE);
                } else if (!phase1 && iter_ > ITER_COUNT) {
                    // Závěrečné vytlačení: po POSLEDNÍM doplnění roztoku se
                    // ještě jednou projde EQUALIZE -> FILL_AIR -> PUSH_AIR a
                    // tento objem se vytlačí pacientovi. Další roztok už se
                    // nepřidává. Na úplný konec se vzduchová stříkačka
                    // naplní na plný objem (výchozí stav pro další použití).
                    setActivity(ACT_AIR_INTAKE);
                    logEvent(LOG_VALVE_AIR_MOVE);
                    airValve_.moveTo(angles_.airSyrToFilter);
                    phase_ = PP_FINAL_VALVE;
                } else {
                    changeState(phase1 ? ST_P1_ADD_SALINE : ST_ITER_ADD_SALINE);
                }
            }
            break;
    }
}

// Konec procedury: naplnění vzduchové stříkačky z atmosféry (S<->F,
// pacient izolován), pak bezpečné polohy ventilů a motory DISABLED.
void PumpController::finalAirFill() {
    if (phase_ == PP_FINAL_VALVE) {
        if (!airValve_.settled()) {
            return;
        }
        float target = VOL_AIR_SYRINGE_MAX_ML - airMl_;
        if (target < 0.0f) {
            target = 0.0f;
        }
        sayPrefix();
        sayVal(F("Naplneni strikacky "), target, 1);
        Serial.println(FP(S_ML_AIR_SF));
        logEvent(LOG_AIR_FILL);
        airSyr_.startMove(target, false, AIR_FILL_SPEED_FACTOR);
        phase_ = PP_FINAL_FILL;
    } else if (airSyr_.idle()) {
        finishAirMove(false);
        safeValves();
        disableSteppers();
        logEvent(LOG_COMPLETE);
        changeState(ST_COMPLETE);
    }
}

// Vyrovnání tlaku lahvičky s atmosférou přes filtr (V<->F).
void PumpController::handleEqualize(bool phase1) {
    switch (phase_) {
        case 0:
            sayPrefix();
            Serial.println(F("Vyrovnani tlaku (V-F)"));
            setActivity(ACT_EQUALIZE);
            logEvent(LOG_EQUALIZE);
            airValve_.moveTo(angles_.airVialToFilter);
            phase_ = 1;
            break;
        case 1:
            if (airValve_.settled()) {
                phaseT_ = millis();
                phase_ = 2;
            }
            break;
        case 2:
            if (millis() - phaseT_ >= EQUALIZE_TIME_MS) {
                changeState(phase1 ? ST_P1_FILL_AIR : ST_ITER_FILL_AIR);
            }
            break;
    }
}

// Nasátí vzduchu z atmosféry do stříkačky (S<->F).
void PumpController::handleFillAir(bool phase1) {
    switch (phase_) {
        case 0:
            setActivity(ACT_AIR_INTAKE);
            logEvent(LOG_VALVE_AIR_MOVE);
            airValve_.moveTo(angles_.airSyrToFilter);
            phase_ = 1;
            break;
        case 1: {
            if (!airValve_.settled()) {
                break;
            }
            // Vždy doplnit na plnou stříkačku, nikdy víc, než pojme
            float target = VOL_AIR_SYRINGE_MAX_ML - airMl_;
            if (target < 0.0f) {
                target = 0.0f;
            }
            sayPrefix();
            sayVal(F("Nasati "), target, 1);
            Serial.println(FP(S_ML_AIR_SF));
            logEvent(LOG_AIR_FILL);
            dispDirty_ = true;
            refreshDisplay();            // překreslit, dokud motor stojí
            // Nasávání jde rychleji - nic se netlačí do pacienta
            airSyr_.startMove(target, false, AIR_FILL_SPEED_FACTOR);
            phase_ = 2;
            break;
        }
        case 2:
            if (airSyr_.idle()) {
                finishAirMove(false);
                // Filtr klade odpor - tlak ve stříkačce/hadičce se po
                // nasátí ještě chvíli vyrovnává, stejná prodleva jako
                // u ST_ITER_EQUALIZE.
                phaseT_ = millis();
                phase_ = 3;
            }
            break;
        case 3:
            if (millis() - phaseT_ >= EQUALIZE_TIME_MS) {
                changeState(phase1 ? ST_P1_PUSH_AIR : ST_ITER_PUSH_AIR);
            }
            break;
    }
}

// Přidání dávky fyziologického roztoku do lahvičky.
void PumpController::handleAddSaline() {
    switch (phase_) {
        case 0:
            // Tolerance 0,1 ml kryje zaokrouhlení kroků; stříkačka se plní
            // reálně o něco víc, takže skutečná zásoba je vyšší než bilance.
            if (salMl_ + 0.1f < VOL_SAL_ITER_ML) {
                // Motory zůstávají ENABLED (drží polohu) - DISABLE je
                // vyhrazeno jen pro ST_COMPLETE a ST_EMERGENCY_STOP.
                safeValves();
                Serial.println(F("# *** Malo roztoku"));
                logEvent(LOG_ERROR);
                changeState(ST_ERROR);
                break;
            }
            sayPrefix();
            sayVal(F("Pridani "), VOL_SAL_ITER_ML, 2);
            sayVal(F(" ml roztoku, zbyde "), salMl_ - VOL_SAL_ITER_ML, 1);
            Serial.println(F(" ml"));
            setActivity(ACT_PHYSIO);
            logEvent(LOG_SALINE_PUSH);
            dispDirty_ = true;
            refreshDisplay();
            salSyr_.startMove(VOL_SAL_ITER_ML, true, SAL_SPEED_FACTOR);
            phase_ = 1;
            break;
        case 1:
            if (salSyr_.idle()) {
                salMl_ -= salSyr_.movedMl();
                dispDirty_ = true;
                sayPrefix();
                Serial.println(F("Ustaleni po roztoku"));
                setActivity(ACT_SETTLE);
                phaseT_ = millis();
                phase_ = 2;
            }
            break;
        case 2:
            // Doběh motoru a vyrovnání tlaků, než se lahvička odtlakuje.
            if (millis() - phaseT_ >= SALINE_SETTLE_MS) {
                refills_ = 0;
                iter_++;
                // I po POSLEDNÍM doplnění roztoku se pokračuje na
                // ST_ITER_EQUALIZE - i tento objem se má ještě vytlačit
                // pacientovi. Procedura se ukončí až v handlePushAir
                // (case 6), kde se pozná, že iter_ > ITER_COUNT, a další
                // roztok se už nepřidává.
                logEvent(LOG_ITER_START);
                if (state_ == ST_P1_ADD_SALINE && stepMode_) {
                    // Fáze 1 potvrzena krok po kroku, iterace běží samy
                    stepMode_ = false;
                    Serial.println(F("# Iterace bezi samy"));
                }
                changeState(ST_ITER_EQUALIZE);
            }
            break;
    }
}

// Pozastaveno: PLAY řeší handleGlobalKeys, tady se nic neděje.
void PumpController::handlePaused() {
}

// ============================================================
//  Displej
// ============================================================

// Překresluje jen při stojících motorech – kreslení řádku trvá ~3 ms
// a nesmí rozhodit časování kroků.
void PumpController::refreshDisplay() {
    if (motorsBusy()) {
        return;
    }
    if (actDirty_) {
        drawActivity();
    }
    uint32_t now = millis();
    if (!dispDirty_ && (now - lastDisplay_) < DISPLAY_REFRESH_MS) {
        return;
    }
    lastDisplay_ = now;
    dispDirty_ = false;

    // 1) iteration k/11 (0 = Fáze 1), 2) residual, 3) physio_vol, 4) prázdný
    char buf[22];
    char *e;
    if (iter_ > ITER_COUNT) {            // vytlačení po posledním roztoku
        appendText(buf, PSTR("iteration final"));
    } else {
        e = appendText(buf, PSTR("iteration "));
        e = appendUint(e, iter_);
        *e++ = '/';
        appendUint(e, (uint8_t)ITER_COUNT);
    }
    disp_.drawRow(0, buf);

    float residual = 100.0f;             // před prvním vytlačením
    if (pushesDone_ > 0) {
        residual = 100.0f * DISP_RESIDUAL_ML / vialMl_;
        for (uint8_t i = 1; i < pushesDone_; i++) {
            residual *= DISP_DILUTION;
        }
    }
    e = appendText(buf, PSTR("residual = "));
    e = appendFixed(e, residual, DISP_RESIDUAL_DEC);
    appendText(e, PSTR("%"));
    disp_.drawRow(2, buf);

    float sal = salMl_ > 0.0f ? salMl_ : 0.0f;
    e = appendText(buf, PSTR("physio_vol = "));
    e = appendFixed(e, sal, DISP_PHYSIO_DEC);
    appendText(e, PSTR("ml"));
    disp_.drawRow(4, buf);

    drawActivity();
}

bool PumpController::motorsBusy() const {
    return (!airSyr_.idle() && !airSyr_.paused())
        || (!salSyr_.idle() && !salSyr_.paused());
}

// Nová akce: text se kreslí hned, stojí-li motory (volá se před startem
// pohybu), jinak až se zastaví - kreslení řádku by rozhodilo kroky.
void PumpController::setActivity(Activity a) {
    if (a == activity_) {
        return;
    }
    activity_ = a;
    actDirty_ = true;
    if (!motorsBusy()) {
        drawActivity();
    }
}

void PumpController::drawActivity() {
    char buf[22];
    strncpy_P(buf, (const char *)pgm_read_ptr(&ACT_TEXTS[activity_]), sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    disp_.drawRow(DISP_ACTIVITY_ROW, buf);
    actDirty_ = false;
}

// Indikátor akce: 4x4 čtverec jezdí ve spodních čtyřech řádcích pixelů zleva
// doprava a zpět, dokud akce běží. Zápis (~1 ms) se vkládá do mezery
// mezi kroky motorů; u rychlých pohybů (perioda < 1 ms) nejpozději po
// IND_FORCE_MS - motor se tím zpozdí o ~1 %, objem se počítá z kroků.
static_assert(IND_PX_STEP <= IND_SIZE, "posun větší než čtverec by nechal stopu");
#define IND_SPAN (IND_SIZE + IND_PX_STEP)   // sloupce zapsané při posunu

void PumpController::updateIndicator() {
    bool anim = activity_ >= ACT_VALVE && activity_ <= ACT_SETTLE;
    uint8_t buf[IND_SPAN] = {0};
    if (!anim) {
        if (indShown_) {                 // smazat čtverec
            disp_.drawStrip(IND_PAGE, indX_, buf, IND_SIZE);
            indShown_ = false;
        }
        return;
    }
    uint32_t dt = millis() - indT_;
    if (dt < IND_STEP_MS) {
        return;
    }
    if (dt < IND_FORCE_MS && (airSyr_.usToNextStep() < IND_SLACK_US
                              || salSyr_.usToNextStep() < IND_SLACK_US)) {
        return;
    }
    indT_ = millis();
    if (!indShown_) {
        memset(buf, IND_BITS, IND_SIZE);
        disp_.drawStrip(IND_PAGE, indX_, buf, IND_SIZE);
        indShown_ = true;
        return;
    }
    if ((indDir_ > 0 && indX_ >= 128 - IND_SIZE) || (indDir_ < 0 && indX_ == 0)) {
        indDir_ = -indDir_;
    }
    // Jeden zápis: odkrytou část staré polohy smazat, novou nakreslit
    uint8_t from;
    if (indDir_ > 0) {
        from = indX_;
        memset(buf + IND_PX_STEP, IND_BITS, IND_SIZE);
    } else {
        from = indX_ - IND_PX_STEP;
        memset(buf, IND_BITS, IND_SIZE);
    }
    disp_.drawStrip(IND_PAGE, from, buf, IND_SPAN);
    indX_ += indDir_;
}
