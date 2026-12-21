// Test tlakového modulu HX710B (+ MPS20N0040D) – samostatný sketch.
// Zapojení jako v produkci: SCK = D11, DOUT = D12, VCC 5 V, GND.
// Výpis (115200 Bd) po každém převodu: t_ms;raw;kPa
//   z + Enter = nová nula (port senzoru v atmosféře)
// Bez dat déle než 1 s vypíše "# zadna data" a stav pinu DOUT:
//   DOUT=1 trvale -> modul nenapájen / DOUT nepřipojen / převod neběží
//   DOUT=0 trvale -> zkrat DOUT na GND nebo prohozené SCK/DOUT
#include <Arduino.h>

const uint8_t PIN_SCK  = 11;
const uint8_t PIN_DOUT = 12;
const uint8_t PULSES = 27;               // 27 = diferenciální vstup, 40 Hz
const float COUNTS_PER_KPA = 1000000.0f; // odhad jako v config.h

volatile uint8_t *sckOut;
volatile uint8_t *doutIn;
uint8_t sckMask, doutMask;
int32_t tare = 0;
bool taring = true;                      // první 2 s po startu = nula
float tareSum = 0.0f;
uint16_t tareN = 0;
uint32_t lastData = 0;
uint32_t lastWarn = 0;

int32_t readRaw() {
    uint32_t v = 0;
    for (uint8_t i = 0; i < PULSES; i++) {
        uint8_t s = SREG;
        cli();
        *sckOut |= sckMask;
        __asm__ __volatile__("nop\n\tnop\n\tnop\n\tnop\n\t");
        bool bit = (*doutIn & doutMask) != 0;
        *sckOut &= (uint8_t)~sckMask;
        SREG = s;
        if (i < 24) {
            v = (v << 1) | (bit ? 1UL : 0UL);
        }
        __asm__ __volatile__("nop\n\tnop\n\tnop\n\tnop\n\t");
    }
    if (v & 0x800000UL) {
        v |= 0xFF000000UL;
    }
    return (int32_t)v;
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_SCK, OUTPUT);
    digitalWrite(PIN_SCK, LOW);
    pinMode(PIN_DOUT, INPUT_PULLUP);
    sckOut = portOutputRegister(digitalPinToPort(PIN_SCK));
    doutIn = portInputRegister(digitalPinToPort(PIN_DOUT));
    sckMask = digitalPinToBitMask(PIN_SCK);
    doutMask = digitalPinToBitMask(PIN_DOUT);
    Serial.println(F("# Test HX710B: t_ms;raw;kPa  (z = nova nula)"));
}

void loop() {
    uint32_t now = millis();
    while (Serial.available()) {
        if (Serial.read() == 'z') {
            taring = true;
            tareSum = 0.0f;
            tareN = 0;
            lastWarn = now;
            Serial.println(F("# nula 2 s..."));
        }
    }
    if (*doutIn & doutMask) {            // převod ještě není hotový
        if (now - lastData > 1000UL && now - lastWarn > 1000UL) {
            lastWarn = now;
            Serial.print(F("# zadna data, DOUT="));
            Serial.println(digitalRead(PIN_DOUT));
        }
        return;
    }
    // DOUT trvale LOW bez platných dat se pozná podle raw (0 nebo -1)
    int32_t raw = readRaw();
    lastData = now;
    if (taring) {
        tareSum += (float)raw;
        tareN++;
        if (tareN >= 80) {               // ~2 s při 40 Hz
            tare = (int32_t)(tareSum / tareN);
            taring = false;
            Serial.print(F("# nula raw="));
            Serial.println(tare);
        }
    }
    Serial.print(now);
    Serial.print(';');
    Serial.print(raw);
    Serial.print(';');
    Serial.println((float)(raw - tare) / COUNTS_PER_KPA, 3);
}
