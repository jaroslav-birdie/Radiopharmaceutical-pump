# Radiopharmaceutical Pump – instrukce pro Claude Code

## Přehled projektu

Zařízení pro řízenou aplikaci radiofarmaka z penicilinkové lahvičky pacientovi.
Imituje gravitační infuzi s iterativním ředěním fyziologickým roztokem.
Platforma: Arduino Uno (ATmega328P @ 16 MHz).

---

## Platforma a hardware

- **MCU**: ATmega328P @ 16 MHz
- **Flash**: 32 KB (512 B rezervováno pro bootloader → použitelných ~31.5 KB)
- **SRAM**: 2 KB – kritický zdroj, sleduj využití
- **EEPROM**: 1 KB
- **Napájení**: 5 V logika
- **Digitální piny**: 0–13 (0, 1 rezervovány pro UART)
- **Analogové vstupy**: A0–A5 (10-bit ADC, ref 5 V nebo AREF)
- **PWM piny**: 3, 5, 6, 9, 10, 11
- **I2C**: A4 (SDA), A5 (SCL)
- **Přerušení**: INT0 = pin 2, INT1 = pin 3

---

## Zapojení pinů (viz config.h)

| Pin | Funkce |
|-----|--------|
| D2  | Enkodér CLK (INT0 – přerušení) |
| D3  | Enkodér DT  (INT1 – přerušení) |
| D4  | Vzduchový stepper – STEP |
| D5  | Vzduchový stepper – DIR |
| D6  | Fyziologický stepper – STEP |
| D7  | Fyziologický stepper – DIR |
| D8  | Enkodér tlačítko |
| D9  | Servo pacientský ventil (PWM) |
| D10 | Servo vzduchový ventil (PWM) |
| D11 | Tlakový modul HX710B – SCK |
| D12 | Tlakový modul HX710B – DOUT |
| D13 | Klávesnice – START |
| A0  | Klávesnice – STOP (nouzové zastavení, 2. stupeň) |
| A1  | Klávesnice – PAUSE / PLAY (nouzové pozastavení a obnovení, 1. stupeň) |
| A2  | Klávesnice – 10 ml + „20 ml" (= volba 25ml lahvičky) na jednom analogovém vstupu (dělič) |
| A3  | nENBL obou DRV8825 (sdíleno, aktivní LOW) |
| A4  | I2C SDA (OLED + FDC1004) |
| A5  | I2C SCL (OLED + FDC1004) |

> **Piny jsou nyní beze zbytku obsazené** (18/18 použitelných pinů D2-D13 + A0-A5).
> Žádná další periferie se už bez uvolnění stávajícího pinu nevejde.
>
> **Klávesnice (od 21. 12.):** společný vodič tlačítek jde **přímo na GND**
> (dřív ho držel A2). Klávesy 10 ml a „20 ml" sdílí **A2** s interním
> pull-upem: „20 ml" přímo na GND, 10 ml přes **10 kΩ** na GND (ADC < 80 =
> „20 ml", 80–600 = 10 ml, nad = nic). STOP a PAUSE mají vlastní piny
> (bezpečnostní tlačítka se nedělí). Tím se uvolnily D11/D12 pro tlak.

> **I2C sdílení**: SDA/SCL je sběrnice, ne bod-bod spojení – OLED (`0x3C`)
> a FDC1004 (`0x50`) se připojují **paralelně na stejné A4/A5** a rozlišují se
> adresou, ne piny. To není konflikt, je to standardní použití I2C. Ověřit jen
> kombinovaný odpor pull-up rezistorů, pokud je má osazený každý modul zvlášť.

> **nENBL DRV8825**: oba drivery sdílí jeden společný pin (nikdy není potřeba
> povolit jen jeden motor nezávisle na druhém). Aktivní LOW = výstupy povoleny.
>
> - **DISABLED**: od zapnutí (`ST_INIT`) až do stisku START (`ST_WAIT_READY`)
>   – obsluha v této době ručně osazuje ventily a stříkačky
> - **ENABLED**: od stisku START po celý zbytek aplikačního procesu –
>   `ST_PAUSED` (nouzové **pozastavení**), `ST_ALARM_EXCESS_AIR` i `ST_ERROR`
>   motory ponechávají ENABLED (drží polohu pístu proti zpětnému tlaku)
> - **DISABLED**: pouze při dokončení (`ST_COMPLETE`) nebo při nouzovém
>   **zastavení** (`ST_EMERGENCY_STOP`) – to jsou jediné dvě situace
>
> Toto je dodatečná HW pojistka nezávislá na generování kroků – i kdyby
> zůstala chyba v logice `StepperMotor`, disablovaný driver motor nepohne.

---

## Mechanika a objemy

- **Vzduchová stříkačka**: 10 ml (0,2 ml/mm), krokový motor + trapézová tyč, stoupání 8 mm/ot.
- **Fyziologická stříkačka**: 60 ml (0,625 ml/mm), krokový motor + trapézová tyč, stoupání 8 mm/ot., zpětná klapka
- **Pacientská hadička**: délka 40 cm, vnitřní průměr 1 mm (~0,31 ml objem)
- **Zpětný ventil v pacientské cestě se nepoužívá** (21. 12. zkoušen, ucpával
  tok i v propustném směru) – zpětný tok hlídá servo ventil pacienta.
- **Penicilinka**: náplň **10 ml nebo 25 ml** (klávesa a pin se dál jmenují
  „20 ml"). Obě varianty jsou (předpoklad) **totožná lahvička** – liší se jen
  náplní, poloha elektrod i kalibrace jsou stejné.

### Výchozí stav stříkaček při startu

| Stříkačka | Výchozí poloha |
|-----------|----------------|
| Vzduchová | 10 ml (plná) |
| Fyziologická | ~60 ml (plná, naplněna ručně před startem) |

Krokové motory **nemají endstopy** – poloha se sleduje výhradně čítáním kroků od výchozího stavu.
Výchozí stav musí být vždy fyzicky zajištěn obsluhou před stiskem START.

### Výška hladiny v penicilince (změřeno 21. 12., lahvičky 177Lu-PSMA i Lutathera)

Výška od **vnějšího dna** lahvičky (= dosedací plocha ve studni):

| Objem [ml] | 2 | 4 | 6 | 8 | 10 | 25 |
|---|---|---|---|---|---|---|
| Výška [mm] | 5,0 | 8,0 | 11,0 | 14,0 | 17,0 | ≈ 39,5 |

- **`h [mm] = 2,0 + 1,5 · V [ml]`**, tedy **`V [ml] = (h − 2,0) / 1,5`**
  (vnitřní průřez ≈ 6,7 cm², průměr ≈ 29 mm). Pod 2 ml tvar dna, neměřitelné.
- **Objem se kvůli smáčení stěn měří špatně → měřit výšku** a objem počítat
  z přímky.
- **Cíl po každém vytlačení: 8,0 mm = 4,0 ml.**

### Měřicí studna

Elektrody jsou ve **studni** (ne na lahvičce). Výšky od dosedací plochy:

| Prvek | Výška | Objem v lahvičce |
|---|---|---|
| spodní prstenec (CIN1) | 5,5 – 8,5 mm | 2,3 – 4,3 ml |
| mezera | 8,5 – 11,5 mm | 4,3 – 6,3 ml |
| horní prstenec (CIN3) | 11,5 – 14,5 mm | 6,3 – 8,3 ml |
| `SHLD2` (aktivní shield) | nad horním prstencem | |

Podrobná historie měření (testy 1–17, produkční běhy) je v
**`tools/level_stop/HISTORIE.md`**, analýzy jednotlivých testů v
`tools/level_stop/ANALYZA_*.md`. Logy pro přehrání: `tools/level_stop/logy/`.

---

## Detekce hladiny – aktuální stav (21. 12.)

**O ukončení tlačení rozhoduje jen kapacita** – vzduch je hnací médium,
detektor nepoužívá čas, rychlost ani objem vzduchu. Výsledek: hladina
**7,98 ± 0,09 mm** (13 zastavení, běh 14:02), stejný bod zastavení
s 25ml lahvičkou (běh 15:31, konečná výška 8,0 mm).

- **Vstup:** jen vzorky s **otevřeným pacientem** (hladina se hýbe i se
  stojícím motorem), příspěvek kapaliny **`L = C − suchá hodnota`** (suché
  hodnoty z kalibrace v prázdné studně, ≈ 1,69 / 1,75 pF). Podíly nad L
  nezávisí na zisku (náplň, samolepka, stínění).
- **Filtr:** koš 12 vzorků (0,6 s), klouzavé okno 8 košů (4,8 s).
- **Stop:** okno **`L3/L1 ≤ 0,37`** (`LVL_STOP_Q_MAX`), hlídáno od začátku
  tlačení. Zálohy: šablona `L3 ≤ 0,40 × max L3` (po aktivaci
  `L3 ≤ 0,85 × max`), vrchol `L1 − L3`, poslední záchrana skok L1 o 25 %
  (jen po aktivaci) = porucha. Při stopu L3/max 0,45–0,55 → šablona
  s rezervou.
- **Pojistka po doplnění vzduchu:** první koš po znovuotevření pacienta
  s `L3/L1 ≤ 0,30` zastaví hned (`KRITICKA HLADINA (po doplneni)`).
- **Před každým tlačením** (klid 2 s, pacient izolován): lahvička je ve
  studni (L1 i L3 ≥ 0,25 pF, jinak čeká na vložení) a hladina nad horním
  prstencem (`L3/L1 ≥ 0,60`, neplatí po chybě a ve Fázi 1b).
- **Tlačení:** klid → předtlak **3 ml** do uzavřené lahvičky → otevření
  pacienta (detektor běží) → tlačení **1 ml / 4 s** (`FLOW_S_PER_ML 4`,
  filtr naladěn na 4–5 s/ml). Při zastavení **ihned `PATIENT_VALVE_ISOLATE`**
  (bez doběhu), pak odtlakování `V↔F`. Došel-li vzduch: pacient zavřen,
  stříkačka doplněna **bez odvzdušnění lahvičky**, detektor drží stav,
  1,5 s po znovuotevření bez vzorků.
- **Fáze 1a/1b:** první vytlačení nese největší aktivitu – doplnění vzduchu
  těsně před prahem se nesmí stát. **1a** tlačí do **předstopu** (okno
  `L3/L1 ≤ 0,80`, `LVL_PRE_Q_MAX`; plató 10 i 25 ml ≥ 0,87), limit doplnění
  6 (`MAX_AIR_REFILLS_P1A`), stop 0,37 platí dál jako pojistka. Po předstopu
  odtlakování → vyrovnání → plná stříkačka → **1b** jako iterace (od
  předstopu do cíle 2,4–3,7 ml vzduchu, k dispozici 7 ml).
- **Předtlak** jede rychlostí tlačení (od 21. 12.), **nasávání vzduchu 4×**
  (S↔F, lahvička zaslepena – s detekcí nesouvisí; 1× v běhu 16:18 stálo
  ≈ 25 s na cyklus), dávka roztoku 3×.
- **Chyby za běhu jsou obnovitelné:** skok L1, hladina pod horním prstencem
  na startu a porucha FDC1004 → motory stojí, pacient izolován, lahvička
  odtlakována, `ST_ERROR`; **Enter = pokračovat** od vyrovnání (porucha
  senzoru nejdřív reinicializuje FDC1004). Je-li hladina už ≤ 0,37, tlačení
  se vynechá. Neobnovitelné: málo roztoku, `ST_ALARM_EXCESS_AIR`, STOP.
- **Dotyk studny** zvedá šum L1 až na ±1 pF a může vyvolat falešný „skok"
  (bezpečný směr). Studna je zaizolovaná.
- **Přehrání:** `tools/level_stop/analyza/replay.cpp` (produkční
  `level_detector.cpp` na PC; vypisuje i předstop), analýza běhu
  `analyza/produkce_2112.py`, Fáze 1a `analyza/faze1a.py`.

### Displej OLED (SH1106 128×64, 8 řádků × 21 znaků)

| Stránka | Obsah |
|---|---|
| 0 | `iteration k/11` (0 = Fáze 1), `iteration final` |
| 2 | `residual = x%` (100 % před 1. vytlačením, pak 4 ml / náplň, každým dalším ×0,5 – konzervativní, skutečně ≈ ×0,485) |
| 4 | `physio_vol = x ml` (zbytek v 60ml stříkačce) |
| 6 | co se děje: `valve move`, `calibration`, `level check`, `pressurization`, `air push`, `air intake`, `pressure equal`, `physio push`, `settling`, `waiting for user`, `paused`, `STOP`, `error`, `air alarm`, `complete` |
| 7 | indikátor: čtverec **4×4 px** (y 60–63) jezdí zleva doprava, dokud akce běží |

Text se kreslí jen se stojícími motory (řádek ≈ 13 ms při I2C 100 kHz),
indikátor (~1 ms) jen do mezery ≥ 1 ms před dalším krokem motoru.
**Náplň lahvičky je povinná volba** při vložení lahvičky: `10` nebo `25`
+ Enter (nebo klávesy 10 ml / „20 ml"); bez volby proces nepokračuje.

### Produkční nastavení

`STEP_MODE_DEFAULT 0`, `LEVEL_MEASURE_PAUSE 0`, `SAMPLE_LOG 1`, `DEBUG 1`.
Po vložení lahvičky proces běží sám až do `HOTOVO`; Enter jen u přípravy,
kalibrace (prázdná studna), vložení lahvičky (+ náplň) a při chybě.
Doba od vložení lahvičky: s pomalým nasáváním i předtlakem **20 min 16 s**
(10 ml, běh 16:18); s nasáváním 4× a pomalým předtlakem odhad **≈ 14,5 min**
(10 ml) / ≈ 17 min (25 ml).

### Samolepka lahvičky

Papírová samolepka na ~60 % obvodu, natočení náhodné. Prstence (celý obvod)
vidí vždy podobný podíl samolepky a v podílu L3/L1 se vliv vykrátí.

---

## Krokové motory – drivery (DRV8825)

Mikrokrokování se nastavuje **čistě hardwarově** piny MS1/MS2/MS3 (interní pull-down,
takže musí být explicitně připojeny) – žádný MCU pin není potřeba:

| MS1 | MS2 | MS3 | Rozlišení |
|-----|-----|-----|-----------|
| 0   | 0   | 1   | **1/16 kroku** (použito v projektu) |

MS1, MS2 → GND, MS3 → logické VCC driveru (trvale zapájeno na desce).
`MICROSTEP_DIV = 16` v `config.h` odpovídá tomuto zapojení.

---

## Tlakový senzor (HX710B + MPS20N0040D) – zatím jen měření

> ⚠️ **21. 12. 17:21: modul HX710B je pro nás nepoužitelný – saturuje
> u ≈ 5,5 kPa** (předtlak 3 ml dá ≈ 9 kPa, saturace už po ≈ 1,9 ml).
> Snímač má rozsah 0–40 kPa (≈ 2,4 mV/kPa), ale HX710B má pevné zesílení
> 128 = jen ±20 mV, offset můstku (raw 2,95 M při 0 kPa) ubere třetinu.
> Měřítko `PRESS_COUNTS_PER_KPA 1e6` z dat sedí řádově (Boyle: ≈ 3 kPa/ml
> při ≈ 34 ml uzavřeného plynu). **Modul je odpojený, sežene se snímač na
> I2C s rozsahem 30–40 kPa** (např. Honeywell ABP 0–5 psi, XGZP6857D,
> MPRLS) – na sběrnici, D11/D12 se uvolní. Firmware zatím běží beze změny
> a bez modulu zapisuje `nan`. Otevřená otázka z logu: po odtlakování
> v klidu 1,23 místo 0 (zbytkový přetlak – pomalý filtr? – nebo posun nuly).

Modul „HX710B Pressure Sensor Module": snímač MPS20N0040D (0–40 kPa,
relativní, můstek) + 24bit ADC HX710B (na některých kusech TM7711).
**Rozhraní není I2C** – SCK (D11) + DOUT (D12), napájení 5 V.

- **Umístění:** vzduchová větev **u lahvičky** (Luer T mezi portem V
  vzduchového ventilu a vzduchovou jehlou) → vidí tlak v lahvičce při
  předtlaku, tlačení, vyrovnání i v izolaci. **Nikdy na kapalinové cestě**
  (čip není odolný proti kapalině, zbytečný objem s aktivitou). Před senzor
  hydrofobní filtr 0,2 µm.
- **Protokol:** DOUT LOW = převod hotový; 27 pulzů SCK = 24 bitů (MSB
  první) + další převod diferenciálně 40 Hz. SCK v HIGH > 60 µs čip uspí →
  každý pulz se zakázaným přerušením (`pressure.cpp`, čtení ~40 µs).
- **Nula** (tára) při kalibraci (lahvička ještě není, jehla v atmosféře),
  po kalibraci řádek `# tlak x kPa raw y` (i v `?`); bez dat
  `# tlak: modul neodpovida, DOUT=1` (bez napájení / OUT nepřipojen /
  prohozené SCK-OUT) nebo `DOUT=0` (OUT na GND).
- **Měřítko je odhad** (`PRESS_COUNTS_PER_KPA 1e6`: ±20 mV = ±2²³ LSB,
  snímač ~2,5 mV/kPa) – ověřit stříkačkou (Boyle: `p = 101,3·(V0/V1 − 1)`
  kPa, V0 včetně hadičky). **Saturace** HX710B (raw ±8 388 607) možná už
  kolem 8–16 kPa; odhad předtlaku 3 ml ≈ 10–20 kPa – ukáže první běh.
- **Zatím o ničem nerozhoduje** – tlak jde jen do logu (sloupec za C1,
  bez modulu `nan`). Plánované pojistky podle naměřených dat: ucpání
  (tlak při tlačení nad mezí), přetlak lahvičky, netěsnost (předtlak
  nezvedne tlak), vyrovnání (tlak před nasáváním k nule). **O zastavení
  na hladině tlak nikdy nerozhoduje.**

---

## Kapacitní snímání hladiny (FDC1004) – HW

Snímací sestava je připojena na I2C (A4/SDA, A5/SCL, adresa `0x50`)
paralelně s OLED (`0x3C`).

### Zapojení vývodů FDC1004

| Vývod | Připojeno | Účel |
|-------|-----------|------|
| **CIN1** | **spodní** prstenec, plně kruhový | spodní kritická hladina (C1, L1) |
| CIN2 | nepřipojeno (svislá elektroda odebrána 26. 11.) | – |
| **CIN3** | **horní** prstenec, plně kruhový | horní kritická hladina (C3, L3) |
| **SHLD1** | opletení **všech** koaxiálních kabelů | aktivní stínění kabeláže |
| **SHLD2** | plošné elektrody naproti sobě, **nad** prstenci | aktivní shield snímacího prostoru |
| CIN4 | nepoužito | volné |

> Mapa ověřena dotykovým testem (testy 14–17): **spodní = CIN1, horní = CIN3**
> (`CH_LOWER_CIN 1`, `CH_UPPER_CIN 3`). `capacitive.cpp` nastavuje čip
> **přesně jako testovací sketch** – 3 měření MEAS1..3 = CIN1..3, CIN2
> nepřipojený. S jen dvěma měřeními (CIN1 + CIN3) vycházely kanály
> zaměněné (běhy 21. 12. 12:44 a 13:07, zastavení v 5,4 mm). Kontrola po
> kalibraci: suché hodnoty ≈ 1,69 / 1,75 pF. Po startu se vypisuje mapa
> a prahy (`# Detekce: spodni C1=CIN1 …`).

### Fyzika signálu (stručně)

- Dokud hladina sahá k `SHLD2`, kapalina je buzená stíněním a prstence ji
  téměř nevidí (malé L, např. 25ml lahvička v klidu L1 1,36 pF). Pod
  `SHLD2` zakrytý prstenec vystoupá, odkrytý spadne na suchou hodnotu.
- Hladina sestupuje: nejdřív se odkryje horní prstenec (L3 klesá, L1 ještě
  roste) → podíl L3/L1 klesá z plató ≈ 0,85–0,93 k 0,37 (≈ 8,0 mm).
- Šum je 1/f a mechanický (ne od motorů), vzniká až s kapalinou; vnější
  stínění ho snížilo ≈ 2×.
- **Doběh** (tok k pacientovi po zastavení motoru) řídí zbytkový přetlak –
  okamžité zavření pacienta ho eliminuje; přetlak se pak projeví jen malým
  skokem hladiny **nahoru** při dalším otevření (bezpečný směr).

> **`SHLD1`/`SHLD2` se nekonfigurují.** Jsou to trvale buzené výstupy, které
> kopírují potenciál snímací elektrody – v registrové mapě pro ně nic není.
> Aktivní shield se proto **nedá** dělat přes `CIN3`: `CONF_MEASx` umí v poli
> CHB jen jiný CIN nebo CAPDAC, žádnou „shield" volbu.
>
> ⚠️ **Vnitřní opletení (SHLD1) nikdy na zem.** Uzemněné opletení koaxu se
> chová jako pasivní guard a naváže kapacitu kabelu (~100 pF/m) přímo na
> vstup – to je nad rozsahem CAPDAC (max 31 × 3,125 pF = 96,9 pF) a citlivost
> tím prakticky zmizí. Na `GND` jde pouze napájecí zem modulu.
>
> ⚠️ **Toto pravidlo platí VÝHRADNĚ pro vnitřní opletení**, ne pro vnější
> stínicí vrstvu – ta na zem naopak **patří**. Viz „Guard vs. screen" níže,
> ať se to jednou nevyloží obráceně.
>
> **Rychlá kontrola správnosti zapojení:** po autokalibraci CAPDAC musí
> vyjít **nízké** hodnoty (jednotky). CAPDAC 25–31 znamená navázanou
> parazitní kapacitu, tedy nejspíš stínění na zemi.
>
> ⚠️ **„Zamrzlý" FDC1004 = vadný kontakt elektrod, ne čip.** Příznak:
> `FDC_CONF` správně (REPEAT=1, MEAS zapnuté), ale `DONE=0` a hodnoty se
> nemění; po každé reinicializaci jen jeden převod. Nastalo v testu 5 i 6,
> vyřešil pohyb koncovkami elektrod na modulu (test 6). Jedno měření, které
> nedoběhne (zkrat/přerušení vstupu nebo stínění), zablokuje v REPEAT
> i ostatní kanály. **Potvrzená příčina (test 6): přepis `CONF_MEASx`
> za běžícího REPEAT.** Zápis, který trefí rozjetý převod, převodník
> zasekne (náhodně, podle načasování). Oprava: konfiguraci zapisovat jen se
> zastaveným měřením – `FDC_CONF = 0`, počkat ~5 ms na doběh převodu,
> zapsat `CONF_MEASx`, teprve pak spustit REPEAT. Po opravě 5 restartů
> po sobě bez jediného zaseknutí. **Platí i pro produkční `capacitive.cpp`.**
> Serva přesto napájet z vlastního zdroje (společná GND) a FDC1004 mít
> s blokovacím kondenzátorem u modulu. Diagnostika v `tools/level_stop/`:
> `f` (po vstupech: saturace / I2C / zamrznutí, s automatickou
> reinicializací). Konektory elektrod zajistit proti pohybu; v produkci
> kontrolu `DONE`/měnících se hodnot dělat při každém startu i za běhu.

### Guard vs. screen – dvě různé funkce, dvě různá zapojení

Klíčové rozlišení, bez kterého se stínění zapojí špatně:

| | **Aktivní guard** (`SHLD1`/`SHLD2`) | **Uzemněný screen** (vnější Cu fólie) |
|---|---|---|
| Potenciál | buzený, kopíruje snímací elektrodu | `GND` |
| Účel | „vygumovat" kapacitu kabelu z měření | Faradayova klec proti vnějšímu poli |
| Proti rušení | **nechrání** – konečná výstupní impedance, natečený proud = napěťová chyba přímo v měření | chrání |
| Vazba na vstup | nulová (není napěťový rozdíl) | nulová, **pokud je za guardem** |

Obojí je potřeba současně – je to standardní **triaxiální** uspořádání:
`střed = signál` → `1. vrstva = SHLD1 (buzený guard)` → `2. vrstva = GND screen`.

> **Vnější vrstvu tedy NIKDY nepřipojovat na `SHLD1`.** Velká plocha na
> buzeném výstupu by (a) nestínila, (b) vyzařovala 25 kHz budicí signál do
> okolí, (c) zatížila shield buffer.

### Vnější stínění (Faradayova klec) – dvě varianty

**Varianta A – fólie jen přes studnu a kabely, FDC1004 venku.** Funguje, ale:
- fólie natěsno na plášti kabelu = ~300 pF/m na shield bufferu; když ho
  nestíhá vybudit, guard přestane přesně kopírovat a kapacita kabelu se
  vrátí do měření → nechat mezi opletením a fólií tloušťku dielektrika
- fólie se nikde nesmí dotknout opletení `SHLD1` (Kapton/smršťovačka mezi
  vrstvami; Cu fólie s vodivým lepidlem je v tomhle zrádná)

**Varianta B (DOPORUČENO) – v kleci je i FDC1004, ven jde jen napájení a I2C.**
Lepší ze tří důvodů:
1. **Definuje zpáteční cestu.** Měříme ~3,8 pF, ale vazba přes sklo vychází
   ~14 pF – rozdíl je sériový člen ~5 pF, z velké části **nedefinovaný
   návrat** přes okolí (voda je plovoucí). Proto je sestava citlivá na to,
   co je zrovna kolem. Uzemněná klec dá vodě stabilní návrat a signál se
   stane funkcí hladiny a ničeho jiného.
2. **Kapacita kabelu odpadá u zdroje** (vodiče ~cm místo desítek cm), místo
   aby se kompenzovala guardem.
3. **Stěnou procházejí jen filtrovatelné signály.** Snímací vodič filtrovat
   nejde (každý filtr je kapacita na vstupu), napájení a I2C ano.

> **Nejdůležitější je dno klece.** `SHLD2` je buzený a v horní části vodu od
> klece odstiňuje – návrat se uzavře hlavně tam, kde žádný guard nestojí
> v cestě, tedy **pode dnem a pod prstencem**. Dno držet blízko a pevně.

Podmínky pro variantu B:
- ✅ **Mechanická tuhost je zásadní** – klec musí být pevně svázaná se studnou.
  Dominantní šum je multiplikativní a mechanický (viz níže), takže poddajná
  fólie kousek od CIN1 šum **vyrábí**, ne odstraňuje.
- ✅ **Zem v jednom bodě**, na analogovou zem FDC1004 uvnitř klece. Klec se
  nesmí nikde jinde dotknout uzemněné části – smyčka kolem DRV8825 by byla
  přímá cesta pro krokový šum.
- ✅ **I2C je nová vstupní cesta rušení** – uvnitř klece vést odděleně od
  snímacích vodičů, sériové rezistory ~100 Ω na SDA/SCL u čipu (zpomalí
  hrany), ven kroucenou dvojlinkou dál od kabeláže motorů.
- ⚠️ **Teplota** – kovová klec změní tepelné časové konstanty. Po instalaci
  nechat hodinu běžet naprázdno a sledovat drift.

---

## Stavový automat – stavy

```cpp
enum State {
    ST_INIT,             // zapnutí; serva okamžitě do definovaných PRACOVNÍCH
                         // poloh – NIKOLI do syrového 0° servo-defaultu
    ST_WAIT_READY,       // osazeno, START spustí kalibraci
    ST_CALIBRATING,      // suché hodnoty v PRÁZDNÉ studně, pak vložení lahvičky
                         // a povinná volba náplně 10 / 25 ml (jen displej)

    // Fáze 1 – jednorázová, sjednocená pro 10 ml i 25 ml
    ST_P1_PUSH_AIR,      // 1a: tlačení do předstopu (L3/L1 <= 0,80), pak
                         // 1b: od plné stříkačky do kritické hladiny (4 ml)
    ST_P1_EQUALIZE,      // vyrovnání tlaku přes filtr (nutné doplnění vzduchu)
    ST_P1_FILL_AIR,      // nasátí dalšího vzduchu do stříkačky z atmosféry
    ST_P1_ADD_SALINE,    // přidání 4,25 ml fyziologického roztoku + 5 s ustálení

    // Iterativní cyklus – opakuje se ITER_COUNT×, plus závěrečné vytlačení
    ST_ITER_EQUALIZE,    // vyrovnání přetlaku přes vzduchový filtr
    ST_ITER_FILL_AIR,    // doplnění vzduchové stříkačky z atmosféry na plný
                         // objem (nikdy víc, než stříkačka pojme)
    ST_ITER_PUSH_AIR,    // vytlačení kapaliny do pacienta až na kritickou hladinu (4 ml);
                         // pokud nestačí nasátý objem, opakuje se
                         // ST_ITER_EQUALIZE → ST_ITER_FILL_AIR stejně jako ve Fázi 1
    ST_ITER_ADD_SALINE,  // přidání 4,25 ml fyziologického roztoku + 5 s ustálení

    // Konec a chyby
    ST_COMPLETE,         // procedura dokončena
    ST_PAUSED,           // 1. stupeň nouzového zastavení – vše pozastaveno,
                         // obnovení tlačítkem PLAY, pokračuje automaticky
    ST_ALARM_EXCESS_AIR, // vyčerpán bezpečnostní limit počtu doplnění vzduchu
                         // bez dosažení kritické hladiny (Fáze 1 i iterace) –
                         // možná netěsnost
    ST_EMERGENCY_STOP,   // 2. stupeň – trvalé zastavení, nutný ruční zásah
    ST_ERROR             // obecná chyba
};
```

> `ST_PAUSED` se používá pro ruční stisk **PAUSE** (automatické pozastavení
> při stagnaci hladiny bylo zrušeno spolu se svislou elektrodou).
> Po zmáčknutí **PLAY** se automat vrací do stavu, ze kterého byl pozastaven,
> a pokračuje bez zásahu obsluhy.

> **Závěrečné vytlačení:** po **posledním** doplnění fyziologického roztoku
> se procedura nekončí – projde se ještě jednou `ST_ITER_EQUALIZE` →
> `ST_ITER_FILL_AIR` → `ST_ITER_PUSH_AIR`, aby se i tento objem dostal
> k pacientovi. Po odtlakování lahvičky se ještě **vzduchová stříkačka
> naplní na plný objem** (S↔F, pacient izolován), pak bezpečné polohy
> ventilů, motory DISABLED a `ST_COMPLETE`; další roztok se už nepřidává.
> Celkem tedy proběhne `ITER_COUNT + 1` vytlačení, ale jen `ITER_COUNT`
> doplnění roztoku v iteracích (plus jedno ve Fázi 1).

---

## Ventily – povolené polohy

> ⚠️ **Zásadní korekce:** trojcestný ventil NIKDY nemá polohu „uzavřeno vůči
> všem třem ramenům". V každé rotační poloze jsou spojena vždy právě 2 ze 3
> ramen a třetí je zaslepené vnitřní geometrií ventilu. Servo pozice **0°
> (výchozí poloha po zapnutí) proto NENÍ bezpečně izolační** – u obou ventilů
> odpovídá reálně otevřené průtokové cestě. Konstanty proto nepojmenováváme
> OPEN/CLOSED, ale podle toho, **které dvě větve jsou spojeny**. Přesné úhly
> se určí experimentálně; níže je pouze sémantika stavů.

### Pacientský ventil (Servo D9)
Tři ramena: **V** (lahvička/dno), **P** (pacient), **C** (zaslepená slepá větev – nikdy nepoužívat)

| Stav | Spojení | Volný/zaslepený port | Použití |
|------|---------|----------------------|---------|
| `PATIENT_VALVE_OPEN` | V ↔ P | C zaslepen | aktivní vytlačování k pacientovi |
| `PATIENT_VALVE_ISOLATE` | V ↔ C | P zaslepen | **bezpečný klidový stav** – pacient plně izolován |

> ⚠️ Poloha spojující **P ↔ C** (pacient ↔ slepá větev) se v kódu **nikdy
> nesmí objevit** – ani jako mezipoloha při přejezdu mezi definovanými stavy,
> pokud by procházela touto kombinací nekontrolovaně (u L-portového ventilu
> s pouze 2 používanými polohami k tomu při přímém pohybu nedochází, ale
> ověř to při návrhu skutečných úhlů).
> Klidový stav systému (ihned po zapnutí i po celou dobu instalace) =
> `PATIENT_VALVE_ISOLATE`, NIKOLI servo 0°. Bezpečnost pacienta na pořadí
> instalace nezávisí – ventil zůstává izolovaný bez ohledu na to, co se
> zrovna osazuje.

### Vzduchový ventil (Servo D10)
Tři ramena: **S** (vzduchová stříkačka), **V** (lahvička/dno), **F** (vzduchový filtr/atmosféra)

| Stav | Spojení | Volný/zaslepený port | Použití |
|------|---------|----------------------|---------|
| `AIR_VALVE_SYRINGE_TO_VIAL` | S ↔ V | F zaslepen | tlačení vzduchu do lahvičky |
| `AIR_VALVE_SYRINGE_TO_FILTER` | S ↔ F | V zaslepen | nasátí vzduchu z atmosféry do stříkačky |
| `AIR_VALVE_VIAL_TO_FILTER` | V ↔ F | S zaslepen | vyrovnání tlaku lahvičky s atmosférou; **provozní klidový stav** během aplikace – stříkačka izolována |

> **Instalační stav (ihned po zapnutí) = `AIR_VALVE_SYRINGE_TO_FILTER`, NIKOLI servo 0°.**
> Liší se od provozního klidového stavu výše – viz „Pořadí instalace" níže,
> proč lahvička žádnou zvláštní ochranu při instalaci nepotřebuje a ventil
> může rovnou sedět v poloze, kterou stejně potřebuje jako první (vyvětrání
> stříkačky). `AIR_VALVE_VIAL_TO_FILTER` zůstává v provozu nadále používaný
> (vyrovnání tlaku po přidání fyz. roztoku, klidový stav po každém tlačení).

### Pořadí instalace

Obsluha nejprve osadí **oba ventily a obě stříkačky**. Lahvička s jehlami
přichází na řadu **až jako úplně poslední krok**, po stisku START a
kalibraci. Díky tomu v lahvičce **nikdy nemůže vzniknout přetlak ani
podtlak** způsobený instalací – připojuje se jehlami do systému, který je
už mechanicky hotový a otevřený do atmosféry. Proto odpadá potřeba
chránit lahvičku volbou konkrétní polohy vzduchového ventilu během
instalace (na rozdíl od dřívějšího návrhu) – jediné, co je potřeba ošetřit,
je neznámý tlakový stav samotné **stříkačky** po ručním osazení pístu (viz
`AIR_VALVE_SYRINGE_TO_FILTER` výše).

---

## Bezpečnostní pravidla (projektová)

- ❌ Pacientský ventil je v `PATIENT_VALVE_OPEN` **výhradně** při aktivním stlačování vzduchové stříkačky (`ST_P1_PUSH_AIR` / `ST_ITER_PUSH_AIR`) – ve všech ostatních stavech musí být v `PATIENT_VALVE_ISOLATE`
- ❌ Vzduchový ventil nikdy nesmí zůstat v `AIR_VALVE_SYRINGE_TO_VIAL` mimo aktivní tlačení – po dokončení kroku okamžitě přejít do `AIR_VALVE_VIAL_TO_FILTER`
- ❌ Poloha spojující pacientskou jehlu se zaslepenou větví ventilu (P↔C) se v kódu **nikdy nepoužívá** – v `config.h` pro ni neexistuje konstanta
- ❌ Ihned po `ST_INIT` (ještě před instalací obsluhou) musí být oba ventily explicitně nastaveny do `PATIENT_VALVE_ISOLATE` a `AIR_VALVE_SYRINGE_TO_FILTER` – **spoléhat na mechanický 0° default serva je nebezpečné**, protože ten odpovídá otevřené průtokové cestě
- ✅ Instalační pořadí je závazné: obsluha nejprve osadí oba ventily a obě stříkačky, lahvička s jehlami přichází na řadu jako poslední – viz „Pořadí instalace" výše
- ✅ Při `ST_EMERGENCY_STOP`: okamžitě `PATIENT_VALVE_ISOLATE`, `AIR_VALVE_VIAL_TO_FILTER`, zastavit oba krokové motory
- ✅ Při `ST_PAUSED`: zastavit oba krokové motory, ventily ponechat v aktuální poloze (na rozdíl od STOP se nemusí uzavírat, protože PAUSE má pokračovat automaticky ve stejném kroku)
- ✅ Pokud FDC1004 hlásí kritickou hladinu při stlačování vzduchu → okamžitě stop motor, `PATIENT_VALVE_ISOLATE`
- ⚠️ Hlídání ucpání (jehla, hadička) **zatím není** – kapacitou z prstenců nejde (nad elektrodami signál stojí, v pásmu prstenců šum předstírá pohyb). **Tlakový senzor se shání** (HX710B saturoval u ≈ 5,5 kPa, bude snímač na I2C) – pojistky až z dat. Do té doby obsluha hlídá tok vizuálně, limit `MAX_AIR_REFILLS` = 3 (Fáze 1a 6)
- ✅ Počet cyklů doplnění vzduchu (`ST_P1_EQUALIZE`/`ST_ITER_EQUALIZE` → `ST_P1_FILL_AIR`/`ST_ITER_FILL_AIR`) se počítá **jak ve Fázi 1, tak v každé jednotlivé iteraci zvlášť**; po překročení `MAX_AIR_REFILLS` bez dosažení kritické hladiny → `ST_ALARM_EXCESS_AIR` (chování jako `ST_EMERGENCY_STOP`, indikuje možnou netěsnost systému)
- ✅ **O ukončení tlačení rozhoduje výhradně detekce změn kapacity** (FDC1004), nikdy objem vytlačeného vzduchu. Vzduch je jen hnací médium; vazba mezi vytlačeným vzduchem a hladinou v lahvičce není stálá (stlačitelnost, tlak v celém systému, měnící se tlak u pacienta). Objem se proto **neučí ani neopakuje** z předchozí iterace – ani po úspěšné detekci v ředicím cyklu se nesmí jen „aplikovat stejné množství vzduchu"
- ✅ Objem vzduchu ve stříkačce se sleduje (čítáním kroků) **jen kvůli správnému plnění stříkačky**: poznat, že dochází a je třeba doplnit, a při nasátí **nikdy nepřekročit kapacitu** (`VOL_AIR_SYRINGE_MAX_ML` = 10 ml, výchozí stav plná) – nasátí doplní stříkačku nejvýš na plný objem

---

## Absolutní zákazy (platformové)

- ❌ **Nikdy nepoužívej `String` třídu** – fragmentuje heap
- ❌ **Nikdy nepoužívej `delay()`** v `loop()` ani v ISR
- ❌ **Nikdy nedynamicky alokuj paměť** (`new`, `malloc`)
- ❌ **Nikdy nepřekračuj 80 % flash** ani **70 % SRAM**
  (flash počítat z **32 256 B** = limit 25 804 B; `avr-size -C` počítá z 32 768 B a jádro linkovat jako knihovnu `core.a`, jinak vyjde o ~0,5 KB víc. 21. 12.: 25 704 B = 79,7 %, další funkce už jen za zkrácení výpisů)
- ❌ **Nikdy nevolej `Serial.print()` v ISR**
- ❌ **Nikdy nevolej blokovací funkce uvnitř ISR**

---

## Povinné vzory

### Časování bez blokování
```cpp
static uint32_t lastTime = 0;
const uint32_t INTERVAL = 500;

if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();
    // akce
}
```

### Konstanty do flash
```cpp
Serial.print(F("Kalibruji..."));
```

### Stavový automat
```cpp
void loop() {
    switch (state) {
        case ST_INIT:           handleInit();         break;
        case ST_CALIBRATING:    handleCalibrating();  break;
        case ST_ITER_PUSH_AIR:  handleIterPushAir();  break;
        // ...
    }
}
```

### Bezpečné ISR
```cpp
volatile bool encoderMoved = false;

ISR(INT0_vect) {
    encoderMoved = true;  // jen příznak, logiku v loop()
}
```

---

## Správa paměti

- Statické buffery s pevnou maximální velikostí
- Nejmenší dostatečný datový typ: `uint8_t`, `int8_t`, `uint16_t`
- Řetězcové literály vždy přes `F()`
- Cíl: **flash < 80 %**, **SRAM < 70 %**

---

## Struktura projektu

```
radiopharmaceutical-pump/
├── Radiopharmaceutical-pump.ino  # setup() a loop(), žádná logika
├── config.h                      # všechny konstanty a pin definice
├── state_machine.h / .cpp        # hlavní stavový automat
├── stepper.h / .cpp              # řízení krokových motorů
├── servo_valve.h / .cpp          # řízení ventilů servomotory
├── capacitive.h / .cpp           # FDC1004 kapacitní senzor (3 měření, používá CIN1 a CIN3)
├── pressure.h / .cpp             # tlakový modul HX710B (SCK + DOUT, zatím jen měření)
├── level_detector.h / .cpp       # detekce kritické hladiny (čistá logika, i na PC)
├── display.h / .cpp              # OLED SH1106 (text po stránkách, indikátor)
├── serial_input.h / .cpp         # ovládání přes Serial Monitor
├── keyboard.h / .cpp             # 5-tlačítková klávesnice (10ml, 20ml, START, PAUSE, STOP)
├── encoder.h / .cpp              # rotační enkodér
├── logger.h / .cpp               # heslovité zprávy z tabulky v PROGMEM (Serial)
├── tools/level_stop/             # testovací sketch, analýzy, logy, přehrání (replay.cpp)
└── CLAUDE.md                     # tento soubor
```

---

## Knihovny projektu

| Knihovna | Zdroj | Účel |
|----------|-------|------|
| `Wire` | Arduino standard | I2C komunikace |
| `EEPROM` | Arduino standard | Uložení úhlů ventilů |
| — (vlastní driver) | `servo_valve.cpp` | Serva přímo přes Timer1 HW PWM (OC1A/OC1B na D9/D10) – nulový jitter, bez knihovny Servo |
| — (vlastní driver) | `display.cpp` | SH1106 128×64 textově po stránkách, bez framebufferu (~0 B SRAM), font 5×7 v PROGMEM |
| — (vlastní driver) | `capacitive.cpp` | FDC1004 přímo přes Wire (3 měření, REPEAT 400 S/s, čtení po 50 ms, kontrola zamrznutí) |

> Externí knihovny (U8g2, FDC1004, Servo) se **nepoužívají** – nahrazeny
> vlastními minimálními drivery bez `String`/`malloc` a bez závislostí.
> Serva na D9/D10 jsou vázána na Timer1 – **piny nelze přesunout**.

---

## Logování a ovládání

Významné akce se vypisují **heslovitě** na Serial z jedné tabulky zpráv
v PROGMEM (`logger.cpp`, `logEvent(LOG_…)`); podrobnosti (`# [Iterace 3/11] …`)
vypisuje `state_machine.cpp`. Řádky `# …` popisují, co systém dělá,
`>>> …` čeká na Enter. Při tlačení se zapisují vzorky
`cyklus;t_ms;faze;vzduch_ml;C1;P_kPa;C3` (50 ms; `P_kPa` = tlak, dřív 0; fáze `k` klid, `r` předtlak,
`p`/`w` pacient otevřen = vzorky detektoru, `e` ostatní), po kalibraci řádek
`# suche hodnoty:`. **Sériová linka 115200 Bd.** Výpisy zůstávají, dokud se
vejdou do flash; při nedostatku místa se začnou omezovat.

### Ovládání přes Serial Monitor (do dodání klávesnice)

`serial_input.cpp`, čte se po řádcích (Serial Monitor musí posílat konec
řádku – „Newline" nebo „Both NL & CR"):

| Vstup | Význam |
|---|---|
| Enter (prázdný řádek) | potvrzení výzvy `>>>` (jako START) |
| `10` / `25` + Enter | náplň lahvičky (u výzvy `VLOZ LAHVICKU`, povinné) |
| jiný text + Enter | potvrzení, text se zapíše do logu (`# obsluha: 8.7`) |
| `k` | krokovací režim zap/vyp (`STEP_MODE_DEFAULT 0` = vypnut) |
| `?` | výpis stavu (stav, vzduch, roztok, C1/C3, suché hodnoty) |
| `p` / `x` | PAUSE/PLAY / nouzový STOP – **hned na znak**, bez Enteru |

Krokovací režim čeká před každým krokem procesu **jen ve Fázi 1**; doplnění
vzduchu uprostřed tlačení se nepotvrzuje nikdy (lahvička pod tlakem); čeká
se vždy jen **mezi** kroky, s izolovaným pacientem a stojícími motory;
PAUSE/STOP a hlídání senzoru běží i během čekání.

> Klávesnice a enkodér zatím nejsou fyzicky dostupné. Kód se píše výhradně
> proti pinům z `config.h` (třídy `Keyboard`/`Encoder`) – po zapojení se jen
> ověří, že fyzické zapojení odpovídá pinům. **Servisní režim** (doladění
> úhlů ventilů enkodérem a uložení do EEPROM) zatím **není** – úhly jsou
> výchozí z `config.h`.

---

## EEPROM – co se ukládá

Jediná hodnota, která musí přežít vypnutí přístroje, jsou **úhly servo ventilů**
(`PATIENT_VALVE_OPEN`, `PATIENT_VALVE_ISOLATE`, `AIR_VALVE_SYRINGE_TO_VIAL`,
`AIR_VALVE_SYRINGE_TO_FILTER`, `AIR_VALVE_VIAL_TO_FILTER`) – každý kus zařízení
má mírně jinou mechanickou nulu serva.

- V `config.h` jsou definovány **výchozí hodnoty** (fallback, použité při první inicializaci)
- Po sestavení konkrétního kusu lze úhly doladit v servisním režimu (enkodér) a uložit do EEPROM
- Při startu se hodnoty načtou z EEPROM; pokud EEPROM neobsahuje platná data (první spuštění), použijí se výchozí hodnoty z `config.h` a rovnou se do EEPROM zapíší
- Žádná jiná provozní data (kalibrace kapacity) se mezi jednotlivými aplikacemi neukládají – každá aplikace začíná vlastní kalibrací od nuly

---

## config.h – klíčové hodnoty (skutečné jsou v `config.h`)

| Oblast | Konstanty |
|---|---|
| Mechanika | `STEPS_PER_MM` 400 (200 kroků × 16 / 8 mm), `AIR_SYR_ML_PER_MM` 0,2, `SAL_SYR_ML_PER_MM` 0,625 |
| Rychlosti | `FLOW_S_PER_ML 4`, `AIR_FILL_SPEED_FACTOR 4`, `PRECOMP_SPEED_FACTOR 1`, `SAL_SPEED_FACTOR 3` |
| Objemy | `VOL_AIR_SYRINGE_MAX_ML 10`, `VOL_SAL_TOTAL_ML 60`, `VOL_SAL_ITER_ML 4,25`, `ITER_COUNT 11`, `PRECOMP_ML 3` |
| Limity | `MAX_AIR_REFILLS 3`, `MAX_AIR_REFILLS_P1A 6` |
| Časy | `SERVO_SETTLE_MS 1000`, `EQUALIZE_TIME_MS 1000`, `SALINE_SETTLE_MS 5000`, `CALIBRATION_MS 3000`, `LVL_REST_MS 2000`, `LVL_RESUME_SETTLE_MS 1500` |
| Detekce | `LVL_BIN_SAMPLES 12`, `LVL_WIN_BINS 8`, `LVL_STOP_Q_MAX 0,37`, `LVL_STOP_C3_FRAC 0,40`, `LVL_ARM_FRAC 0,85`, `LVL_STEP_DROP 0,25`, `LVL_START_Q_MIN 0,60`, `LVL_VIAL_MIN_PF 0,25`, `LVL_PRE_Q_MAX 0,80`, `LVL_RESUME_BIN_Q_MAX 0,30` |
| Senzor | `FDC1004_ADDR 0x50`, `CH_LOWER_CIN 1`, `CH_UPPER_CIN 3`, `CAP_SAMPLE_MS 50` |
| Tlak | `PIN_PRESS_SCK 11`, `PIN_PRESS_DOUT 12`, `PRESS_SCK_PULSES 27`, `PRESS_COUNTS_PER_KPA 1e6` (odhad), `PRESS_TIMEOUT_MS 300` |
| Klávesnice | `PIN_KEY_LADDER A2`, `KEY_ADC_20ML_MAX 80`, `KEY_ADC_10ML_MAX 600` |
| Displej | `DISP_VIAL_ML 10` / `DISP_VIAL_ML_LARGE 25`, `DISP_RESIDUAL_ML 4`, `DISP_DILUTION 0,5`, `IND_*` |
| Ventily (výchozí úhly) | pacient OPEN 0° / ISOLATE 90°; vzduch S↔V 90° / S↔F 0° / V↔F 180° |
| Ostatní | `BAUD_RATE 115200`, `SAMPLE_LOG 1`, `LEVEL_MEASURE_PAUSE 0`, `STEP_MODE_DEFAULT 0` |

---

## Workflow pro každý úkol

1. **Před implementací**: Přečti `config.h` a existující `.h` soubory
2. **Plánování**: Pro změny > 1 soubor navrhni plán a čekej na schválení
3. **Implementace**: Dodržuj vzory z tohoto souboru
4. **Ověření**: Po každé změně spusť kompilaci:
   ```
   arduino-cli compile --fqbn arduino:avr:uno .
   ```
   Pokud arduino-cli není dostupné (offline prostředí), lze přeložit přímo
   přes `avr-g++` (balíčky `gcc-avr avr-libc arduino-core-avr`).
   Oprav **všechny** warningy i errory
5. **Shrnutí**: Uveď využití flash a SRAM z výstupu kompilátoru

---

## Styl kódu

- **Jazyk komentářů**: čeština
- **Jazyk identifikátorů**: angličtina, popisné názvy
- **Odsazení**: 4 mezery (ne tabulátory)
- **Závorky**: K&R styl
- Jedna funkce = jeden úkol, max ~30 řádků
- Žádná „magická čísla" – vše jako konstanty v `config.h`

---

## Ladění

```cpp
#define DEBUG 1

#if DEBUG
  Serial.print(F("Stav: "));
  Serial.println(state);
#endif
```

Před finální verzí nastav `#define DEBUG 0`.

---

## Časté chyby – kontrolní seznam

- [ ] Žádný `delay()` v `loop()`
- [ ] Žádná `String` třída
- [ ] Všechny `volatile` proměnné sdílené s ISR
- [ ] Řetězcové literály přes `F()`
- [ ] Flash < 80 %, SRAM < 70 %
- [ ] Poloha P<->C (pacient <-> zaslepená větev) se v kódu nikde nevyskytuje
- [ ] Ihned po ST_INIT nastaveny oba ventily do pracovních poloh (PATIENT_VALVE_ISOLATE, AIR_VALVE_SYRINGE_TO_FILTER) – ne spoléhat na 0° default
- [ ] Pacientský ventil v PATIENT_VALVE_ISOLATE při každém stavu kromě ST_P1_PUSH_AIR / ST_ITER_PUSH_AIR
- [ ] MAX_AIR_REFILLS ošetřen ve Fázi 1 i v každé iteraci → ST_ALARM_EXCESS_AIR
- [ ] Tlačení končí jen detekcí kapacity; objem vzduchu se neučí, sleduje se jen pro doplnění stříkačky (nikdy nad `VOL_AIR_SYRINGE_MAX_ML`)
- [ ] Kompilace bez warningů
