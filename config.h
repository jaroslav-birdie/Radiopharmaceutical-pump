#pragma once
#include <Arduino.h>

// ============================================================
//  Radiopharmaceutical Pump – centrální konfigurace
//  Všechny konstanty a piny na jednom místě.
// ============================================================

// === LADĚNÍ ===
#define DEBUG 1
// Krokovací režim: před každým krokem procesu (tlačení, vyrovnání tlaku,
// doplnění vzduchu, přidání roztoku) se vypíše, co přijde, a čeká se na
// Enter. Za běhu přepíná příkaz 'k'. Produkční běh: vypnuto (proces běží
// sám od vložení lahvičky až do HOTOVO).
#define STEP_MODE_DEFAULT 0

// === PINY – ENKODÉR (HW zatím nepřipojen; funkci supluje Serial) ===
#define PIN_ENC_CLK      2    // INT0
#define PIN_ENC_DT       3    // INT1
#define PIN_ENC_BTN      8

// === PINY – KROKOVÉ MOTORY (DRV8825, 1/16 mikrokrok pevně HW zapojením MS pinů) ===
#define PIN_AIR_STEP     4
#define PIN_AIR_DIR      5
#define PIN_SAL_STEP     6
#define PIN_SAL_DIR      7
#define PIN_STEPPER_EN   A3   // nENBL obou driverů spojen na 1 pin (aktivní LOW)

// Úroveň DIR pinu pro směr "stlačování stříkačky" (ověřit dle skutečného zapojení)
#define AIR_DIR_PUSH_LEVEL   HIGH
#define SAL_DIR_PUSH_LEVEL   HIGH

// nENBL DRV8825: LOW = výstupy povoleny, HIGH = výstupy odpojeny (vysoká impedance)
#define STEPPER_ENABLED_LEVEL   LOW
#define STEPPER_DISABLED_LEVEL  HIGH

// === PINY – SERVA (Timer1 HW PWM: OC1A/OC1B – piny NELZE přesunout) ===
#define PIN_SERVO_PATIENT  9    // OC1A
#define PIN_SERVO_AIR     10    // OC1B

// === PINY – KLÁVESNICE (5 tlačítek, HW zatím nepřipojen; funkci supluje Serial) ===
// Společný vodič tlačítek přímo na GND. Klávesy 10 ml a "20 ml" sdílí
// analogový vstup A2 (interní pull-up ~35 kOhm): "20 ml" přímo na GND,
// 10 ml přes KEY_LADDER_R_10ML na GND. STOP a PAUSE mají vlastní piny.
#define PIN_KEY_LADDER   A2   // 10 ml + "20 ml" (dělič)
#define PIN_KEY_START    13
#define PIN_KEY_STOP     A0   // nouzový STOP – 2. stupeň
#define PIN_KEY_PAUSE    A1   // PAUSE/PLAY – 1. stupeň
// Úrovně ADC děliče: 10 kOhm proti pull-upu 20-50 kOhm = 170-340 LSB
#define KEY_ADC_20ML_MAX     80     // pod touto hodnotou = "20 ml" (zkrat na GND)
#define KEY_ADC_10ML_MAX    600     // mezi = 10 ml, nad = nic stisknuto
#define KEY_ADC_MS          10UL    // perioda analogRead (~0,11 ms blokuje)

// === PINY – TLAKOVÝ MODUL HX710B (SCK + DOUT, není I2C) ===
#define PIN_PRESS_SCK    11
#define PIN_PRESS_DOUT   12

// === PINY – I2C (fixní pro Uno): A4 = SDA, A5 = SCL (OLED + FDC1004) ===

// === SERVA – PŘEVOD ÚHLU NA PULZ ===
#define SERVO_MIN_US       544    // pulz pro 0 stupňů
#define SERVO_MAX_US      2503    // pulz pro logických 180° - natažen o ~10°
                                   // nad nominál (MG996R obvykle snese, ověřit
                                   // při kalibraci, že servo u dorazu nevrčí/
                                   // netáhne nadměrný proud)
#define SERVO_SETTLE_MS   1000    // doba přejezdu ventilu (1 s dle zadání)

// === PACIENTSKÝ VENTIL – VÝCHOZÍ ÚHLY (doladit experimentálně, ukládá se do EEPROM) ===
// Pozor: servo 0 stupňů NENÍ bezpečná izolační poloha (viz CLAUDE.md)!
#define PATIENT_VALVE_OPEN_DEFAULT        0   // V<->P spojeno (tlačení k pacientovi)
#define PATIENT_VALVE_ISOLATE_DEFAULT    90   // V<->C spojeno, pacient izolován (KLIDOVY STAV)
// Poloha P<->C se v kódu nesmí nikdy definovat ani použít.

// === VZDUCHOVÝ VENTIL – VÝCHOZÍ ÚHLY (doladit experimentálně, ukládá se do EEPROM) ===
#define AIR_VALVE_SYRINGE_TO_VIAL_DEFAULT    90   // S<->V (tlačení vzduchu do lahvičky)
#define AIR_VALVE_SYRINGE_TO_FILTER_DEFAULT  0   // S<->F (nasátí vzduchu z atmosféry)
#define AIR_VALVE_VIAL_TO_FILTER_DEFAULT    180   // V<->F, stříkačka izolována (KLIDOVY STAV)

// === EEPROM – ADRESY ===
#define EEPROM_MAGIC_VALUE           0xA6
#define EEPROM_ADDR_VALID_FLAG        0
#define EEPROM_ADDR_PATIENT_OPEN      1
#define EEPROM_ADDR_PATIENT_ISOLATE   2
#define EEPROM_ADDR_AIR_SYR_TO_VIAL   3
#define EEPROM_ADDR_AIR_SYR_TO_FILT   4
#define EEPROM_ADDR_AIR_VIAL_TO_FILT  5

// === MECHANIKA ===
#define SCREW_PITCH_MM         8.0f   // mm na otáčku trapézové tyče
#define STEPS_PER_REV        200      // celých kroků na otáčku (1,8 stupně)
#define MICROSTEP_DIV         16      // mikrokrokování DRV8825 (HW: MS1=0 MS2=0 MS3=1)
#define STEPS_PER_MM  ((STEPS_PER_REV * MICROSTEP_DIV) / SCREW_PITCH_MM)   // = 400

// Průřez stříkaček – ml na mm zdvihu (KALIBROVAT na konkrétních stříkačkách!)
#define AIR_SYR_ML_PER_MM      0.2f   // 10ml stříkačka
#define SAL_SYR_ML_PER_MM      0.625f   // 60ml stříkačka

// === RYCHLOST APLIKACE ===
#define FLOW_S_PER_ML          4        // 1 ml za 4 sekundy (obě stříkačky; ověřeno během 21. 12. 14:02)
#define AIR_FILL_SPEED_FACTOR  4        // nasávání vzduchu 4x rychleji (S-F, lahvička zaslepena; běh 16:18 s 1x: +25 s/cyklus)
#define PRECOMP_SPEED_FACTOR   1        // předtlak = rychlost tlačení (obsluha 21. 12., dřív 4)
#define SAL_SPEED_FACTOR       3        // dávka roztoku do lahvičky (odvzdušněna přes filtr)
                                        // Tlačení k pacientovi zůstává vždy 1 ml / FLOW_S_PER_ML s (detekce).
#define SAMPLE_LOG             1        // 1 = zápis vzorků při tlačení: cyklus;t_ms;faze;vzduch_ml;C1;P_kPa;C3
                                        // (formát sketche level_stop, přehrání replay.cpp / lmode)
#define LEVEL_MEASURE_PAUSE    0        // 1 = po každém zastavení čekat na Enter (měření výšky hladiny)

// === OBJEMY (ml) ===
#define VOL_AIR_SYRINGE_MAX_ML  10.0f
#define VOL_SAL_TOTAL_ML        60.0f   // 60ml stříkačka (viz SAL_SYR_ML_PER_MM)
#define VOL_SAL_ITER_ML          4.25f  // dávka roztoku na 1 krok: zbytek po zastavení ~4,15 ml
                                        // (hladina ~8,8 mm) -> ředění zhruba na polovinu;
                                        // 12 dávek (Fáze 1 + 11 iterací) = 51 ml z 60 ml
#define ITER_COUNT               11      // počet iterativních cyklů po Fázi 1


// === BEZPEČNOSTNÍ LIMITY ===
#define MAX_AIR_REFILLS          3      // max. doplnění vzduchu (Fáze 1 i každá iterace zvlášť); testy 9-12 max. 2
#define MAX_AIR_REFILLS_P1A      6      // Fáze 1a (předvytlačení): 25ml lahvička potřebuje víc vzduchu

// === ČASOVÁNÍ PROCESU ===
#define EQUALIZE_TIME_MS      1000UL    // vyrovnání tlaku přes filtr (po roztoku / po nasátí; ověřit)
#define SALINE_SETTLE_MS      5000UL    // pauza po dávce roztoku: doběh motoru, vyrovnání tlaků (obsluha 21. 12.)
#define CALIBRATION_MS        3000UL    // kalibrace = suché hodnoty (prázdná studna sd 0,002 pF)
#define CAP_SAMPLE_MS           50UL    // perioda čtení FDC1004
#define DISPLAY_REFRESH_MS     500UL    // perioda překreslení OLED (jen při stojících motorech)

// === DISPLEJ – ODHAD ZBYTKU (jen zobrazení, řízení neovlivňuje) ===
// residual = podíl původní aktivity v lahvičce: po 1. vytlačení
// DISP_RESIDUAL_ML / DISP_VIAL_ML (4/10 = 40 %), každé další vytlačení
// (po ředění) x DISP_DILUTION (20 %, 10 %, 5 % ...).
#define DISP_VIAL_ML          10.0f     // náplň lahvičky - povinná volba při vložení (Serial "10" / klávesa 10 ml)
#define DISP_VIAL_ML_LARGE    25.0f     // druhá varianta (Serial "25" / klávesa 20 ml)
#define DISP_RESIDUAL_ML       4.0f     // zbytek po zastavení (test 17: 4,03 ml)
#define DISP_DILUTION          0.5f     // ředění na jedno vytlačení
#define DISP_RESIDUAL_DEC         4     // desetinná místa residual [%]
#define DISP_PHYSIO_DEC           2     // desetinná místa physio_vol [ml]
#define KEY_DEBOUNCE_MS         30UL    // odskok tlačítek

// === TLAKOVÝ SENZOR (HX710B + MPS20N0040D, ve vzduchové větvi u lahvičky) ===
// Zatím jen měření do logu (sloupec za C1 místo dřívější C2 = 0).
#define PRESS_SCK_PULSES        27      // 27 pulzů = další převod diferenciální 40 Hz
#define PRESS_DATA_BITS         24
#define PRESS_TIMEOUT_MS       300UL    // bez dat déle = senzor chybí / porucha
#define PRESS_RAW_SAT      8388000L     // |raw| nad tímto = saturace (+-2^23)
// ODHAD (ověřit): +-20 mV = +-2^23 LSB (419 LSB/uV) x ~2,5 mV/kPa snímače.
// Kalibrace stříkačkou (Boyle): uzavřený vzduch V0 stlačený na V1 dá
// p = 101,3 x (V0/V1 - 1) kPa (V0 včetně hadičky k senzoru).
#define PRESS_COUNTS_PER_KPA 1000000.0f

// === KAPACITNÍ SENZOR FDC1004 ===
#define FDC1004_ADDR          0x50
#define FDC_RESET_MS            10      // po softwarovém resetu čipu
#define FDC_STOP_MS              5      // po zastavení měření, než se zapíše konfigurace
#define FDC_START_MS            30      // po spuštění REPEAT, než jsou první výsledky
#define FDC_FROZEN_LIMIT        10      // tolik bitově stejných vzorků za sebou = čip neměří
#define CAPDAC_STEP_PF       3.125f     // krok CAPDAC
#define CAPDAC_MAX              31
#define FDC_RAW_PER_PF   524288.0f      // 2^19 LSB na pF
#define FDC_RAW_NEAR_FULL 7000000L      // nad tímto se zvýší CAPDAC (autokalibrace)

// Mapa kanálů: který vstup FDC1004 (1-3) čte kterou elektrodu. Ověřuje se
// DOTYKOVÝM TESTEM (prst na elektrodě = kanál ~16 pF), ne popisky.
// Testy 6-12 (studna 3/3/3 mm): spodní CIN1, horní CIN3. Od 26. 11. plně
// kruhové prstence, svislá elektroda (CIN2) odebrána. Dotykový test 26. 11.
// (po odstranění cínového můstku) ukázal spodní CIN3 / horní CIN1 – průběh
// testu 13 a dotykové testy 14-17 (18.-21. 12.) ale potvrdily opak:
// spodní prstenec CIN1, horní CIN3.
#define CH_LOWER_CIN             1      // spodní prstenec (C1)
#define CH_UPPER_CIN             3      // horní prstenec (C3)

// === DETEKCE HLADINY (tools/level_stop, test 17: 8,05 +- 0,10 mm = 4,03 ml) ===
// Jen porovnání hodnot signálu – žádný čas, rychlost ani objem vzduchu.
// Od 26. 11. vše nad PŘÍSPĚVKEM KAPALINY L = C - suchá hodnota (kalibrace):
// podíly nezávisí na zisku (náplň, inkoust). Prahy z přehrání testů 10-12
// (20 cyklů, tools/level_stop/analyza/lmode): odhad 8,9 +- 0,26 mm, stejné
// zastavení při zisku x0,5 / x1 / x2. Hrubé pF při zisku x0,7 nezastavily.
// Vzorky jen s otevřeným pacientem; filtr: koš LVL_BIN_SAMPLES vzorků,
// klouzavé okno LVL_WIN_BINS košů. Naladěno na FLOW_S_PER_ML = 5, ověřeno i se 4.
#define LVL_BIN_SAMPLES         12      // koš = 12 vzorků (0,6 s při 20 vz./s)
#define LVL_WIN_BINS             8      // okno = 8 košů
#define LVL_STOP_Q_MAX       0.37f      // stop: L3/L1 <= 0,37 (od začátku tlačení; cíl zbytek 4,0 ml
                                        // = 8,0 mm; test 17: 8,05 +- 0,10 mm, při zastavení 0,360-0,367)
#define LVL_ARM_FRAC         0.85f      // aktivace: C3 <= 0,85 x vlastní maximum
#define LVL_STOP_C3_FRAC     0.40f      // záloha (šablona): L3 <= 0,40 x vlastní maximum
                                        // (test 17: při zastavení podílem L3/max 0,458-0,469)
#define LVL_PEAK_DROP        0.10f      // záloha: C1 - C3 pokles o 10 % výšky hrbu
#define LVL_STEP_DROP        0.25f      // poslední záchrana: koš L1 o 25 % pod větším ze 2 předchozích
                                        // (15 % na L dalo 1 falešný skok v testu 11)
#define LVL_MAX_Q_MIN        0.60f      // L3/L1 v okamžiku maxima L3 (jen zápis; data 0,68-0,95)
#define LVL_FIT_C1_MIN       0.95f      // shoda: C1 >= 0,95 x max C1 ...
#define LVL_FIT_C3_ZONE      0.65f      // ... dokud C3 > 0,65 x max C3
#define LVL_FIT_CHECK_C3     0.80f      // shoda: při C3 = 0,80 x max C3 ...
#define LVL_FIT_RISE_MIN     0.15f      // ... musí (C1 - C3) - d0 >= 0,15 x max C3

// Kontrola před každým tlačením (lahvička uzavřená, pacient izolován)
#define LVL_START_Q_MIN      0.60f      // L3/L1 >= 0,60 na startu (data 0,70-1,07, v mezeře ~0,5)
#define LVL_VIAL_MIN_PF      0.25f      // L1 i L3 >= 0,25 pF (prázdná lahvička +0,05)
// Fáze 1a (předvytlačení): první tlačení se ukončí dřív, aby doplnění
// vzduchu nepadlo těsně před práh. Fáze 1b pak dotlačí od čerstvě plné
// stříkačky jako iterace (od q <= 0,80 do stopu 2,9-3,9 ml vzduchu, 26 tlačení
// běhů 21. 12.; 25 ml: plató >= 0,877).
#define LVL_PRE_Q_MAX        0.80f      // předstop: okno L3/L1 <= 0,80
// Pojistka po doplnění vzduchu: hladina mohla během uzavření dosáhnout cíle
// (běh 14:35, Fáze 1: koš 0,35 při doplnění). První koš po znovuotevření
// s L3/L1 <= 0,30 zastaví hned (při běžném stopu je poslední koš 0,29-0,32).
#define LVL_RESUME_BIN_Q_MAX 0.30f
#define LVL_REST_MS          2000UL     // klid pro kontrolu před tlačením (rezervy prahů >> šum průměru)
#define LVL_RESUME_SETTLE_MS 1500UL     // po znovuotevření pacienta (doplnění) bez vzorků - jako
                                        // ve sketchi testů 9-12 (přechodový jev ventilu)

// === PŘEDTLAK (před otevřením pacienta, pacient izolován) ===
// Pevný objem; dřívější výpočet (plyn 30+10+1 ml x 60 cmH2O / 90 kPa) dával 2,68 ml.
#define PRECOMP_ML             3.0f     // předtlak vzduchem do uzavřené lahvičky

// === OLED SH1106 128x64 ===
#define OLED_ADDR             0x3C
#define OLED_COL_OFFSET          2   // interní RAM SH1106 je 132 px široká,
                                     // viditelných je jen prostředních 128
                                     // (pokud je obraz vodorovně posunutý,
                                     // zkus 0 nebo 4)

// Řádky OLED: 4 textové řádky na stránkách 0/2/4/6, na posledním (6) co se
// právě děje. Stránka 7 (y 56-63) je bez textu - ve spodních dvou řádcích
// pixelů (y 60-63) jezdí 4x4 čtverec jako indikátor probíhající akce.
#define DISP_ACTIVITY_ROW        6   // textový řádek "co se děje"
#define IND_PAGE                 7   // stránka indikátoru
#define IND_BITS              0xF0   // y 60-63 ve stránce 7
#define IND_SIZE                 4   // šířka čtverce [px]
#define IND_PX_STEP              2   // posun čtverce [px]
#define IND_STEP_MS            60UL  // perioda posunu (cesta přes šířku ~3,7 s)
#define IND_FORCE_MS          240UL  // nejdéle bez posunu i při rychlém motoru
#define IND_SLACK_US         1000UL  // posun jen, je-li do dalšího kroku motoru >= 1 ms
                                     // (zápis čtverce ~1 ms při I2C 100 kHz)

// === SÉRIOVÁ LINKA ===
#define BAUD_RATE           115200     // 115200 kvůli zápisu vzorků (20 řádků/s); Serial Monitor nastavit stejně
