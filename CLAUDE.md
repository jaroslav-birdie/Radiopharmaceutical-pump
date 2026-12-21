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
| D11 | Klávesnice – 10 ml |
| D12 | Klávesnice – 20 ml |
| D13 | Klávesnice – START |
| A0  | Klávesnice – STOP (nouzové zastavení, 2. stupeň) |
| A1  | Klávesnice – PAUSE / PLAY (nouzové pozastavení a obnovení, 1. stupeň) |
| A2  | Klávesnice – 6. pin (společná/řídicí linka, upřesnit dle návrhu klávesnice) |
| A3  | nENBL obou DRV8825 (sdíleno, aktivní LOW) |
| A4  | I2C SDA (OLED + FDC1004) |
| A5  | I2C SCL (OLED + FDC1004) |

> **Piny jsou nyní beze zbytku obsazené** (18/18 použitelných pinů D2-D13 + A0-A5).
> Žádná další periferie se už bez uvolnění stávajícího pinu nevejde.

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

- **Vzduchová stříkačka**: 10 ml, krokový motor + trapézová tyč, stoupání 8 mm/ot.
- **Fyziologická stříkačka**: 60 ml, krokový motor + trapézová tyč, stoupání 8 mm/ot., zpětná klapka
- **Pacientská hadička**: délka 40 cm, vnitřní průměr 1 mm (~0,31 ml objem)
- **Zpětný ventil v pacientské cestě se nepoužívá** (21. 12. zkoušen, ucpával
  tok i v propustném směru) – zpětný tok hlídá servo ventil pacienta.
- **Penicilinka**: 10 ml nebo 25 ml varianta (klávesa a piny se dál jmenují 20 ml)

### Výchozí stav stříkaček při startu

| Stříkačka | Výchozí poloha |
|-----------|----------------|
| Vzduchová | 10 ml (plná) |
| Fyziologická | ~60 ml (plná, naplněna ručně před startem) |

Krokové motory **nemají endstopy** – poloha se sleduje výhradně čítáním kroků od výchozího stavu.
Výchozí stav musí být vždy fyzicky zajištěn obsluhou před stiskem START.

**Penicilinka**: 10 ml i 25 ml varianta jsou (předpoklad, ověřit) fyzicky **totožná lahvička** – liší se pouze
množstvím náplně, ne geometrií. Poloha snímací elektrody (kritická hladina) i kalibrační
postup jsou tedy pro obě varianty identické.

### Výška hladiny v penicilince (změřeno 21. 12., platí pro obě lahvičky)

Výška hladiny od **vnějšího dna** lahvičky (= dosedací plocha ve studni).
Lahvičky **177Lu-PSMA** i **177Lu-Lutathera** mají po přeměření stejnou
závislost:

| Objem [ml] | 2 | 4 | 6 | 8 | 10 |
|---|---|---|---|---|---|
| Výška [mm] | 5,0 | 8,0 | 11,0 | 14,0 | 17,0 |

- **`h [mm] = 2,0 + 1,5 · V [ml]`**, tedy **`V [ml] = (h − 2,0) / 1,5`**
  → 1,5 mm/ml ≈ 0,67 ml/mm (vnitřní průřez ≈ 6,7 cm², průměr ≈ 29 mm).
  Pod 2 ml tvar dna, neměřitelné. Pro 20 ml ≈ 32 mm.
- Lutathera má vypouklé dno, PSMA téměř rovné – na přímce nad 2 ml se to
  neprojevilo. Měřené odchylky (Lutathera 8 ml 14,5 / 10 ml 18 mm) = chyba
  odečtu kvůli smáčení stěn.
- **Zbytek objemu se kvůli smáčení stěn měří špatně → vyhodnocovat výšku**
  a objem počítat z přímky.
- ⚠️ Starší tabulka (do 21. 12.) měla `h = 2,5 + 1,5 · V` → všechny objemy
  v poznámkách k testům 5–15 jsou o **0,33 ml podhodnocené** (např. testy
  9–12: 8,65 mm = 4,43 ml, ne 4,1 ml; test 15: 9,14 mm = 4,76 ml).
- **Mezera mezi prstenci 3 mm ≈ 2,0 ml** roztoku, prstenec 3 mm ≈ 2,0 ml.

### Měřicí studna (test 6)

Elektrody už nejsou nalepené na lahvičce, ale ve **studni**. Výšky od
dosedací plochy dna (= vnější dno lahvičky):

| Prvek | Výška | Objem v lahvičce |
|---|---|---|
| spodní prstenec (CIN1) | 5,5 – 8,5 mm | 2,3 – 4,3 ml |
| mezera | 8,5 – 11,5 mm | 4,3 – 6,3 ml (2,0 ml) |
| horní prstenec (CIN3) | 11,5 – 14,5 mm | 6,3 – 8,3 ml |

(objemy podle `V = (h − 2,0) / 1,5`)

- Při zdvojování (přidat R v každém cyklu) to je 6 ml roztoku na cyklus,
  54 ml za 9 iterací – `VOL_SAL_TOTAL_ML` / `VOL_SAL_ITER_ML` v `config.h`
  bude potřeba upravit.
- Výsledky testu 5 (nalepené elektrody 2 / 4 / 2 mm) pro studnu (3 / 3 / 3 mm)
  neplatí v absolutních hodnotách; protokol `tools/level_stop/TEST6.md`.
- **Suché kapacity** se v přístroji dají měřit jen **bez lahvičky** (při
  kalibraci, lahvička se vkládá až potom). Test 6 měří i prázdnou lahvičku,
  aby se ukázal příspěvek skla a opakovatelnost usazení.
- **Výsledek testu 6** (`tools/level_stop/ANALYZA_TEST6.md`): ostrý **skok**
  všech kanálů naráz (pravděpodobně hladina u hrotu jehly) je stálý
  referenční bod. `C3/C1 ≤ 0,7` padá 6,27 ± 0,19 ml vzduchu před skok
  (= střed horního prstence); plató C3/C1 ve studni ≈ 0,55 (test 5: 0,40);
  přechody široké (~5,6 ml vzduchu 10–90 %). **Kombinace:** zastavení
  `C3/C1 ≤ 0,72` (nejrobustnější, ±0,26 ml), pojistka `C1 − C3` pod 75 %
  vlastního maxima (2,1 ± 0,3 ml před skokem); součet nepoužitelný.
  Horní prstenec suchý stabilní
  (sklo +0,08 pF), v 1. měření CIN1 a CIN2 driftovaly (−0,5 / −1 pF za
  minutu). **Opakované měření** (po kontrole konektorů): šum 0,002–0,01 pF,
  sklo +0,10 / +0,03 / +0,06 pF (C1/C2/C3), opakovatelnost vložení C1
  ±0,006 pF, drift všech kanálů ≤ 0,08 pF/min → **suchá hodnota bez
  lahvičky v provozu stačí** (~3 % signálu).
- **Test 7 – zastavení na vrcholu `C1 − C3`** (`tools/level_stop/TEST7.md`,
  zvolená varianta). **Vzduch je jen hnací médium** – jeho spotřeba
  s hladinou nesouvisí a detekce ji nepoužívá (jen: je ve stříkačce
  vzduch, nebo doplnit?). Detektor běží na čase, kdykoli je pacient
  otevřený (`p`, `w`; hladina se hýbe i se stojícím motorem): koše 12
  vzorků, okno 8 košů, aktivace `C3 ≤ 0,85 × max C3`, stop při poklesu
  rozdílu o 10 % výšky hrbu, poslední záchrana skok C1 > 15 % proti
  většímu ze 2 předchozích košů; před tlačením C3/C1 ≥ 0,8. Na datech
  testu 6 zastaví vždy před skokem při C1 4,64–4,77 / C3 2,68–2,73 pF;
  skutečnou výšku hladiny měří obsluha.
  **Výsledek testu 7** (`tools/level_stop/ANALYZA_TEST7.md`): hladina po
  zastavení **4,08 ± 0,28 mm** (zbytek ≈ 1,3 ± 0,15 ml) – velmi opakovatelné,
  ale 1,5 mm **pod** spodním prstencem. Vrchol C1 − C3 sám leží ≈ 6,3 mm
  (oprava po testu 8; původní odhad 8 mm stál na chybném předpokladu),
  detektor ho potvrdí až ≈ 9 s toku později (široký hrb, okno 4,8 s). Kratší okno → předčasná zastavení.
  C1 v klidu po zastavení s výškou nesouvisí. Otevřené: rezerva do skoku
  (odkrytí jehly?) vs. zastavení výš podílem C3/C1.
  **1,3 ml není bezpečné** – cíl je hladina v mezeře ≈ 8,5 mm (≈ 4 ml).
- **Test 8** (`tools/level_stop/TEST8.md`), geometrie beze změny: zastavuje
  **koleno** `C1 − C3` (nárůst za 4,8 s < 0,5 × největší nárůst a rozdíl už
  vzrostl o ≥ 1,5 × ten nárůst), záloha vrchol, poslední záchrana skok C1.
  Šum koleno jen uspíší (víc zbytku). **Výsledek** (`ANALYZA_TEST8.md`):
  **6,72 ± 0,67 mm** (≈ 2,8 ml), koleno nastává prakticky na vrcholu.
  Z 10 změřených výšek testů 7+8 (jen analýza, rychlost se do řízení
  nedostane): `C3 ≤ 0,78 × max` leží ≈ 8,8 mm, `C3 ≤ 0,75 × max` ≈ 8,4 mm,
  `C3/C1 ≤ 0,68` ≈ 8,9 mm, přechody leží níž, než odpovídá geometrii.
  Návrh testu 9: první z `C3 ≤ 0,78 × max` / `C3/C1 ≤ 0,68`, záloha
  koleno → vrchol → skok (přehrání 8,7 ± 0,45 mm). **Jeden prstenec**
  by bod zastavení určil taky (`C3 ≤ 0,7 × max` ≈ 10,5 ± 0,7 mm), druhý je
  ale nutný pro kontrolu výchozího stavu (C3/C1), zálohu a kontrolu pořadí.
  **Šablona bez času** (`ANALYZA_TEST8.md`): v souřadnicích `C3 / max C3`
  (postup hladiny) a `C1 / max C1` se všech 15 cyklů kryje (±0,01–0,02);
  vrchol C1 − C3 vždy při `C3 ≈ 0,61 × max` (≈ 6,3 mm). Časová šablona
  nejde (potřebovala by rychlost). Zastavení `C3 ≤ 0,78 × max` = bod
  šablony; pás C1 proti C3 slouží jako kontrola shody průběhu.
- **Test 9** (`tools/level_stop/TEST9.md`): zastaví první z
  `C3 ≤ 0,78 × max C3` (šablona) / `C3/C1 ≤ 0,68`, záloha koleno → vrchol
  → skok C1. Kontrola shody jen do logu (`# SHODA ***`): C1 < 0,95 × max
  dokud C3 > 0,65 × max; při C3 = 0,80 × max musí rozdíl vzrůst ≥ 0,15 × max
  C3. Přehrání 15 cyklů: 8,7 ± 0,45 mm, bez falešné poruchy shody.
  Měření suchých elektrod `D` ze sketche odebráno (flash).
  **Pozor:** log z 13. 11. 15:46 je ještě sketch testu 8 (koleno): výšky
  7,7 / 6,8 / 6,3 mm, koleno celkem 6,9 ± 0,6 mm. Proložení z testů 7+8
  předpovědělo nové výšky s chybou ≤ 0,6 mm. **Prázdná studna (bez
  lahvičky) prošla kontrolou C3/C1 ≥ 0,8** (0,93) → kontrola výchozího
  stavu musí porovnat klid i se suchou hodnotou bez lahvičky (s náplní
  C1/C3 ≥ 3,3 pF, bez lahvičky ≈ 2,0 pF).
  **Výsledek testu 9** (`tools/level_stop/ANALYZA_TEST9.md`): hladina
  **8,72 ± 0,27 mm** (zbytek **4,15 ± 0,18 ml**), cíl splněn, předpověď
  z testů 7+8 sedí. Šablona a podíl C3/C1 nastávají současně
  (C3/max 0,775–0,785), kontrola shody vždy OK. Zbývá: kontrola přítomnosti
  lahvičky, C3/C1 ≥ 0,90 na startu, maximum z plató, vyřadit koleno, test
  se startem uprostřed plató (iterace ≈ 7 ml).
- **Test 10** (`tools/level_stop/TEST10.md`): zastavení jako test 9,
  koleno vyřazeno (záviselo na rychlosti). Nové kontroly: suché hodnoty
  v prázdné studně před sérií; před tlačením C1 i C3 ≥ suchá + 0,5 pF
  (lahvička je tam) a C3/C1 ≥ 0,88; při aktivaci C3/C1 v okamžiku maxima C3
  ≥ 0,88 (maximum z plató), jinak zastavení a konec série (dosavadní
  data 0,914–1,03). Cyklus 1 nejdřív bez lahvičky, cykly 3–5 náplň ≈ 7 ml
  (start jako v iteraci).
  **Výsledek testu 10** (`tools/level_stop/ANALYZA_TEST10.md`): plná
  lahvička 8,74 ± 0,23 mm, start iterace (≈ 7 ml) 8,76 ± 0,23 mm; testy 9+10
  (10 cyklů) **8,75 ± 0,21 mm** (8,4–9,0). U ≈ 7 ml se maximum C3 podcení,
  zastaví ale podíl C3/C1 ≤ 0,68 (nezávislý na maximu) – kritéria se
  doplňují. Kontroly C3/C1 ≥ 0,88 (start i maximum) jsou na hraně (0,893–0,902)
  → snížit na 0,80. Zkouška bez lahvičky v logu chybí (ze starších dat by
  práh +0,5 pF start odmítl).
- **Test 11** (`tools/level_stop/TEST11.md`): prahy kontrol C3/C1 (start
  i maximum) sníženy na **0,80**; cyklus 1 nejdřív bez lahvičky, cykly 2–3
  7 ml, 4–5 6 ml. **Plán převodu do produkce:** `tools/level_stop/PLAN_PREVODU.md`
  (nový `level_detector.h/.cpp`, 3 kanály v pF, suché hodnoty v kalibraci,
  okamžité zavření pacienta) – čeká na schválení.
  **Výsledek testu 11** (`tools/level_stop/ANALYZA_TEST11.md`, bez
  stínění): start bez lahvičky odmítnut (−0,005 pF nad suchou). Testy 9–11
  (15 cyklů) **8,70 ± 0,22 mm** nezávisle na náplni (9–14 / 7 / 6 ml).
  U 6 ml zastavil podíl hned při aktivaci – byl pod 0,68 už dřív → **podíl
  hlídat od začátku tlačení** (před aktivací ve všech cyklech ≥ 0,72),
  kontrolu maxima z plató jen zapisovat (6 ml: 0,82), start C3/C1 ≥ 0,70.
  Šum vzniká až s kapalinou (prázdná studna sd 0,002 pF, s lahvičkou
  0,3–0,5 pF v klidu) – stínění porovnat hlavně tady.
  **Test 11 se stíněním** (`tools/level_stop/ANALYZA_TEST11_STINENI.md`):
  šum při tlačení ≈ 2,2× nižší (C1 0,49 → 0,22, C3 0,32 → 0,14 pF), signál
  −10 %, tvar v šabloně beze změny, výšky 8,58 ± 0,25 mm. **Všech 20 cyklů
  testů 9–11: 8,67 ± 0,23 mm (8,34–9,0)**, nezávisle na náplni i stínění.
  Suché hodnoty se stíněním C1 1,69 / C3 1,74 pF. ⚠️ Plná lahvička (hladina
  nad `SHLD2`) jen +0,58 pF nad suchou → kontrola lahvičky (+0,5 pF) na hraně.
  Neověřeno: pauza na sestupu, 20ml lahvička. **Rychlost tlačení je vždy
  1 ml / 5 s** (rozhodnutí obsluhy) – filtr detekce je na ni naladěný.
  **Od 21. 12. `FLOW_S_PER_ML 4`** (1 ml / 4 s) – kompletní běh 14:02 proběhl
  s touto rychlostí, výšky 7,98 ± 0,09 mm, ponecháno.
- **Test 12** (`tools/level_stop/TEST12.md`): podíl C3/C1 ≤ 0,68 hlídaný
  **od začátku tlačení**, kontrola maxima z plató jen zápis, start
  C3/C1 ≥ 0,70, lahvička ≥ suchá + 0,25 pF, max. 6 doplnění; před sérií
  měření prázdné lahvičky; cykly 20 ml / bez lahvičky + 9–14 ml / 7 / 6 / 6 ml.
  **Výsledek testu 12** (`tools/level_stop/ANALYZA_TEST12.md`): 8,58 ± 0,25 mm;
  **testy 9–12 (25 cyklů): 8,65 ± 0,23 mm (8,2–9,0), zbytek ≈ 4,1 ml** při
  startu 6 / 7 / 9–14 / 20 ml, s i bez stínění, i s doplněním vzduchu po
  aktivaci. Podíl od začátku zastavil u 6 ml před aktivací, nikde předčasně.
  Lahvička: prázdná +0,05 pF, s kapalinou +0,58 až +1,98 pF → práh 0,25 pF
  sedí.
- **Převedeno do produkce** (`tools/level_stop/PLAN_PREVODU.md`, stav):
  `level_detector.h/.cpp` = přepis detektoru ze sketche testu 12; přehrání
  logů testů 9–12 přes produkční kód (`tools/level_stop/analyza/replay.cpp`)
  zastaví na **stejném vzorku** jako sketch. Tlačení: klid (od 25. 11. 2 s) s kontrolou
  lahvičky (čeká se, dokud lahvička není) a C3/C1 ≥ 0,70 → předtlak →
  otevření pacienta (detektor běží) → tlačení; při zastavení **ihned
  `PATIENT_VALVE_ISOLATE`**, pak `V↔F` (`FLUID_DRAIN_MS` zrušen). Doplnění
  vzduchu uprostřed tlačení **bez odvzdušnění** lahvičky (jako v testech),
  detektor drží stav. ⚠️ Hlídání stagnace (`NO_FLOW_TIMEOUT_MS`, svislá
  elektroda) by podle logu testu 12 zbytečně pozastavilo 1–15× za tlačení –
  na zařízení 25. 11. potvrzeno (2 pauzy za 7 s) → **vypnuto** (`NO_FLOW_WATCH 0`).
  Svislá elektroda se za celé tlačení změní jen o 0,1–0,4 pF (v testu 11
  cyklus 2 dokonce vzroste), za 3 s ≈ 0,01 pF proti šumu 0,1–0,5 pF.
  **Náhrada (jen zápis):** při zastavení musí být okno C2 aspoň o 1 %
  (`LVL_C2_DROP_MIN`) pod vlastním maximem z tlačení – bez času; testy
  9–12: pokles 1,6–17 %, žádné falešné varování; log `kontrola C2`.
  **Zařízení 25. 11.:** falešná porucha „skok C1" 2 s po otevření pacienta
  (C1 2,40 → ≥ 3,27 → 2,78 pF, okno ještě neplné) – přechodový jev otevření
  s předtlakem. Skok C1 se proto hlídá **až po aktivaci** (pád pod spodní
  prstenec je možný jen po průchodu horním); přehrání testů 9–12 beze změny.
- **Prodlevy zkráceny (25. 11.):** po přejezdu ventilu (servo 1 s) už nic
  navíc, klid před tlačením 2 s, předtlak **pevně 3 ml** (dřív výpočet
  2,68 ml) a hned otevření pacienta, tlačení hned po dojezdu ventilu
  (dřív 3 + 5 s), vyrovnání přes filtr 1 s (dřív 3 s), kalibrace 3 s.
  Ponecháno 1,5 s bez vzorků po znovuotevření pacienta při doplnění vzduchu
  (stejně jako ve sketchi testů 9–12). Ověřit na zařízení.
- **Svislá elektroda odebrána, prstence plně kruhové (26. 11.):** firmware
  měří jen 2 kanály (MEAS1 = CIN1, MEAS2 = CIN3), hlídání stagnace
  i kontrola C2 zrušeny; přehrání testů 9–12 beze změny. Prahy detekce
  (0,68 / 0,78 / 0,85, start 0,70, lahvička +0,25 pF) jsou z původních
  prstenců – **ověřit výšku hladiny** po zastavení s novými prstenci.
  První běh 26. 11. zkreslil **cínový můstek mezi prstenci**; po opravě
  dotykový test: **spodní prstenec = CIN3, horní = CIN1** → `CH_LOWER_CIN 3`,
  `CH_UPPER_CIN 1` (C1/C3 ve výpisech dál znamenají spodní/horní).
- **Měřicí pauza a zrychlení (26. 11.):** `LEVEL_MEASURE_PAUSE 1` – po
  každém zastavení (pacient izolován, lahvička odtlakována) výzva změřit
  výšku hladiny, napsaný text se zapíše do logu (`# obsluha: 8.7`), Enter
  pokračuje. Mimo tlačení k pacientovi rychleji: nasátí vzduchu 4×, předtlak
  4×, dávka roztoku 3× proti 1 ml / 5 s; tlačení k pacientovi beze změny
  (detekce). Odhad ~13,5 min bez čekání na obsluhu (dřív ~20,5 min).
  *(21. 12.: nasátí a předtlak vráceny na 1× = rychlost tlačení, roztok 3×.)*
- **Detekce nad příspěvkem kapaliny (26. 11.):** běh s inkoustem (signál
  kapaliny ~poloviční) nezastavil – hrubé pF obsahují suchý základ, podíly
  se posouvají k poměru suchých hodnot. Detektor i kontrola startu teď
  pracují s `L = C − suchá`: stop `L3/L1 ≤ 0,52`, šablona `L3 ≤ 0,65 × max`,
  skok 25 %, start `L3/L1 ≥ 0,60`. Přehrání testů 10–12: hrubé pF při zisku
  ×0,7 nezastaví 0/20, L při ×0,5/×1/×2 stejný vzorek, odhad 8,9 ± 0,26 mm
  (`tools/level_stop/ANALYZA_LMODE.md`). **Ověřit na zařízení s měřením výšek.**
- **Zápis vzorků (26. 11.):** `SAMPLE_LOG 1` – při každém tlačení řádek
  `cyklus;t_ms;faze;vzduch_ml;C1;0;C3` každých 50 ms (formát sketche,
  fáze `k` klid, `r` předtlak, `p`/`w` pacient otevřen = vzorky detektoru,
  `e` ostatní); řádek `# suche hodnoty:` po kalibraci. Přehrání:
  `replay.cpp` (i `-g<zisk>`) a `analyza/lmode/det.py`, které čtou i produkční
  log (zastavení = `KRITICKA HLADINA`, výška = `# obsluha:`). **Sériová
  linka 115200 Bd** (dřív 9600) – Serial Monitor nastavit stejně.
- **Plně kruhové prstence zastavují níž (26. 11., 13:47):** produkční běh
  s prahy z testů 9–12 zastavil hladinu ve **4,5 mm** (cíl ~8,7 mm); stará
  verze (hrubé pF, šablona 0,78) by zastavila stejně. Prahy jsou z jiné
  geometrie → **test 13** (`tools/level_stop/TEST13.md`): statický žebříček
  objemů 2–10 ml (`S`) a dynamická série se šablonou `L3 ≤ f × max`,
  f = 0,90/0,85/0,80/0,75/0,70, s měřením výšky; čistý roztok i inkoust.
  Do vyhodnocení **produkci s pacientskou cestou nespouštět**.
  **První běh testu 13 (15:07):** mapa byla **prohozená** – při tlačení se
  první odkrývá CIN3 → **horní = CIN3, spodní = CIN1** (sketch `n123`;
  dotykový test zopakovat). Šablona tak hlídala spodní prstenec (5,5
  a 4,5 mm). Podíl horní/spodní `L3/L1` se staticky i dynamicky kryje
  (start 0,89, 8,5 mm 0,30, 7 mm 0,255, 5,5 mm 0,23–0,24) → **test 13b**
  zastavuje podílem, r = 0,45/0,40/0,35/0,31/0,28; cíl ≈ 0,31.
  Produkční `config.h` mapu opravil převod 21. 12. (viz test 17).
  **Test 14** (18. 12., `tools/level_stop/ANALYZA_TEST14.md`): dotykový test
  potvrdil spodní = CIN1, horní = CIN3. Práh r 0,68…0,30 → výška 9,8…6,5 mm
  plynule (`h ≈ 3,77 + 8,57·r`, ±0,14 mm), „koleno“ z 13b se nepotvrdilo.
  **Cíl 8,7 mm ⇒ r ≈ 0,57.** Start 0,89–0,92, žádné předčasné zastavení.
  Záloha vrchol L1 − L3 leží ≈ 4,5 mm. Zbývá opakovatelnost (q0.57, start 10 i 7 ml).
  **Inkoust se už netestuje (18. 12.):** mění smáčivost skla – lahvičky jsou
  ošetřené tak, aby na nich radiofarmakum ani fyziologický roztok nenechávaly
  film; inkoust film tvoří a zpožďuje pokles signálu nad hladinou (vysvětluje
  běhy s inkoustem 26. 11.). Výsledky s inkoustem pro provoz neplatí.
  **Test 15** (21. 12., `tools/level_stop/ANALYZA_TEST15.md`): pevně r = 0,57,
  5× 10 ml + 3× 7 ml → **9,14 ± 0,14 mm (8,95–9,34)**,
  nezávisle na náplni; o 0,45 mm výš než předpověď z testu 14 (posun mezi
  dny). Šum v klidu 3× nižší než v testu 14. Šablona 0,65 nikde nepředběhla podíl.
  Podle nové přímky 9,14 mm = **4,76 ml**. Cíl 4,0 ml = **8,0 mm** → r ≈ 0,44–0,50.
  **Cílový zbytek 4,0 ml (obsluha 21. 12.)** → test 16 (`tools/level_stop/TEST16.md`):
  r = 0,47, 5× 10 ml, pauzy zkrácené jako v produkci.
  **Výsledek testu 16** (`tools/level_stop/ANALYZA_TEST16.md`): **8,64 ± 0,15 mm**
  (8,5–8,9, ≈ 4,43 ml), o 0,64 mm nad cílem; zrychlení výsledek nezhoršilo.
  Dnešní sklon jen ≈ 5 mm / r (test 14: ≈ 8,6) – **posun mezi dny je hlavní
  chyba** (v rámci dne ±0,15 mm). Test 17: **r = 0,37** (předpověď 7,9–8,2 mm).
  ⚠️ Produkční šablona `L3 ≤ 0,65 × max` by zasáhla dřív než podíl
  (L3/max při stopu 0,57–0,59) → při převodu snížit nebo jen zápis.
  **Test 17** (r = 0,37, `ANALYZA_TEST17.md`, nový přesnější způsob měření
  výšky): **8,05 ± 0,10 mm = 4,03 ml – cíl splněn.** Při stopu L3/max 0,46–0,47
  → produkční šablonu snížit na 0,40 (nebo jen zápis). Pokus se zpětným
  ventilem (ucpaný tok): 20 ml vzduchu, detektor správně nezastavil.
  Posun mezi dny = chyba odečtu obsluhy (21. 12.), neřeší se.
  **Převedeno do produkce (21. 12.):** `CH_LOWER_CIN 1`, `CH_UPPER_CIN 3`,
  `LVL_STOP_Q_MAX 0,37`, `LVL_STOP_C3_FRAC 0,40`. Přehrání přes produkční
  detektor (`replay.cpp`, logy v `tools/level_stop/logy/`): test 17 všech
  5 cyklů podílem na stejném vzorku jako sketch; testy 14–16 (r ≥ 0,45)
  žádné dřívější zastavení, šablona 0,40 nikde nepředběhla podíl.
  Neověřeno na zařízení: produkční běh s měřicí pauzou, start ≈ 7 ml.
  **Produkční běh 21. 12. 12:44 zastavil vždy ≈ 5,4 mm:** kanály prohozené
  (start L3/L1 1,09 / iterace 1,9–2,2, při stopu L1 0,6 / L3 2,5 pF, vždy
  záloha „vrchol“, „C1 klesá předčasně“) – nejspíš nahrán firmware před
  převodem (stará mapa). Obsluha: prstence prohozené být nemohou →
  kontrola `L3/L1 > 1,00` na startu zrušena, zůstává jen výpis mapy a prahů
  po startu (`# Detekce: spodni prstenec C1=CIN1 …`). Příčina běhu 12:44
  nevyjasněna (suché hodnoty 1,947 / 1,486 pF proti 1,69 / 1,745 ve sketchi).
  **Běh 13:07 se stejným výsledkem (5,4 mm) už s novým firmwarem** – při
  vyjmutí/vložení lahvičky se „C1" chová jako horní prstenec. Jediný rozdíl
  proti sketchi: produkce měřila jen MEAS1 = CIN1 + MEAS2 = CIN3, sketch
  MEAS1..3 = CIN1..3. Stejný rozpor byl i 26. 11. (dotykový test v produkci
  horní = CIN1, sketch testu 13 opak) → `capacitive.cpp` teď nastavuje čip
  **přesně jako sketch** (3 měření, CIN2 nepřipojený). Ověřit na zařízení
  (suché hodnoty mají vyjít ≈ 1,69 / 1,75 pF).
  **Produkční běh 21. 12. 13:16 po opravě:** suché 1,692 / 1,746 pF, start
  L3/L1 0,94, všechna zastavení podílem (0,353–0,368), výšky **8,2 / 8,0 /
  8,0 / 8,0 / 8,0 / 8,0 mm** (Fáze 1 + iterace 1–5) – oprava potvrzena.
- **Po dávce roztoku pauza 5 s** (`SALINE_SETTLE_MS`, doběh motoru
  a vyrovnání tlaků). **OLED (21. 12.):** `iteration k/11` (0 = Fáze 1,
  `iteration final` = vytlačení po posledním roztoku), `residual = x%`
  (100 % před 1. vytlačením, pak `DISP_RESIDUAL_ML / DISP_VIAL_ML` = 40 %
  a každým dalším vytlačením ×0,5), `physio_vol = x ml` (zbytek ve 60ml
  stříkačce), 4. řádek prázdný. Náplň 10 ml je zatím pevná.
  Od 21. 12. residual na 4 a physio_vol na 2 desetinná místa
  (`DISP_RESIDUAL_DEC`, `DISP_PHYSIO_DEC`).
- **Běh 21. 12. 13:39 (dotyk studny v iteraci 6):** Fáze 1 + iterace 1–5
  8,0 / 8,1 / 8,4 / 8,0 / 8,0 / 8,0 mm. V iteraci 6 dotyk zvedl šum C1
  na ±1 pF → „skok C1“ při L3/L1 = 0,50 (hladina ještě nad cílem) =
  **falešná porucha od dotyku**, bezpečný směr (pacient izolován).
- **Produkční nastavení (21. 12.):** `STEP_MODE_DEFAULT 0`, `LEVEL_MEASURE_PAUSE 0`,
  `SAMPLE_LOG 1`, `FLOW_S_PER_ML 4` – po vložení lahvičky běží proces sám až
  do `HOTOVO`; Enter jen u přípravy, kalibrace (prázdná studna), vložení
  lahvičky a při chybě.
- **Kompletní produkční běh 21. 12. 14:02** (`tools/level_stop/ANALYZA_PRODUKCE_2112.md`):
  Fáze 1 + 11 iterací + závěrečné vytlačení bez zásahu, 13× zastavení
  podílem, **7,98 ± 0,09 mm (3,98 ± 0,06 ml)**, šablona 0,40 s rezervou
  (L3/max 0,46–0,48). Absolutní L kolísá ve dvou úrovních ±10 %, podíl ne;
  šum od I6 3–10× vyšší, bez vlivu. Strojní čas 12,5 min (iterace ≈ 54 s,
  z toho tlačení 23 s), s měřením obsluhou 17,8 min. Skutečné ředění
  ≈ 0,485/iteraci → `residual` na displeji (×0,5) je konzervativní.
- **Automatický běh 21. 12. 14:35** (`tools/level_stop/ANALYZA_PRODUKCE_2112_AUTOMAT.md`,
  bez měření výšek): od vložení lahvičky **11 min 55 s bez zásahu**, 13× stop
  podílem, L3/L1 při stopu 0,359 ± 0,006 (běh 14:02: 0,362 ± 0,004 = 8,0 mm).
  **Fáze 1:** vzduch došel, když hladina už byla v cíli (koš 0,35, okno 0,42);
  po doplnění 1,5 s bez vzorků + 3 koše → stop o ≈ 0,2–0,3 mm níž (bezpečný
  směr). Možná úprava (neprovedena): po znovuotevření stop, je-li koš ≤ 0,30.
- **Fáze 1 rozdělena na 1a/1b (21. 12.)** – první vytlačení nese největší
  aktivitu, doplnění vzduchu těsně před prahem (běh 14:35) se nesmí opakovat.
  **1a (předvytlačení):** jako dosud, navíc **předstop** při okně
  `L3/L1 ≤ 0,80` a `L1 ≥ 1,5 pF` (`LVL_PRE_Q_MAX`, `LVL_PRE_L1_MIN`; L1 hlídá,
  že hladina 25ml lahvičky už je pod `SHLD2`), limit doplnění
  `MAX_AIR_REFILLS_P1A` = 6, stop 0,37 platí dál jako pojistka. Po předstopu:
  pacient izolován → odtlakování → vyrovnání → plná stříkačka → **1b** jako
  iterace (klid bez kontroly 0,60, jako po přerušení; je-li už ≤ 0,37,
  tlačení se vynechá) → předtlak 3 ml → tlačení do 0,37 → roztok. Přehrání
  26 produkčních tlačení: od předstopu do stopu **2,4–3,7 ml** vzduchu
  (k dispozici 7 ml po předtlaku); v zápisu vzorků je Fáze 1 teď **dva
  cykly** (14 místo 13). **Pojistka po doplnění** (všechna tlačení): první
  koš po znovuotevření s `L3/L1 ≤ 0,30` (`LVL_RESUME_BIN_Q_MAX`) zastaví hned
  (`KRITICKA HLADINA (po doplneni)`); v přehrání zasáhne jen Fázi 1 běhu
  14:35 (o 1,2 s dřív), ostatní zastavení na stejném vzorku.
  `replay.cpp` vypisuje i předstop. **Ověřit na zařízení**, 25ml lahvička
  ve studni neověřena.
- **OLED – co se děje (21. 12.):** 4. textový řádek (stránka 6) ukazuje akci:
  `valve move`, `calibration`, `level check`, `pressurization`, `air push`,
  `air intake`, `pressure equal` (i odtlakování po zastavení), `physio push`,
  `settling`, `waiting for user`, `paused`, `STOP`, `error`, `air alarm`,
  `complete`. Text se kreslí jen se stojícími motory (před startem pohybu;
  řádek ≈ 13 ms při I2C 100 kHz). **Indikátor:** 4×4 čtverec (od běhu 25 ml,
  dřív 2×2) ve spodních řádcích pixelů (stránka 7, y 60–63, bez textu) jezdí zleva doprava a zpět, dokud
  akce běží (`valve move` … `settling`); posun 2 px / 60 ms, zápis ~0,9 ms
  jen do mezery ≥ 1 ms před dalším krokem motoru, u rychlých pohybů
  (nasátí, předtlak) vynuceně nejpozději po 240 ms (motor o ~1 % pomaleji).
  Displej celkem 8 řádků textu × 21 znaků; volné stránky 1, 3, 5, 7.
  ⚠️ Flash **78,9 %** – rezerva do 80 % jen ~1 kB.
- **Běh 25 ml 21. 12. 15:31** (`tools/level_stop/ANALYZA_PRODUKCE_2112_25ML.md`,
  automatický, výška měřena jen na konci: **8,0 mm**): 13× stop podílem
  0,362 ± 0,006 (= běh 14:02 s výškami 8,0 mm), přehrání na stejném vzorku.
  Fáze 1a: 2 doplnění vzduchu na plató (L3/L1 ≈ 0,9), předstop po 19,7 ml
  tlačení (L3/L1 0,797, L3/max 0,95), plató ≥ 0,877. Fáze 1b: start 0,748,
  předtlak + 3,4 ml, bez doplnění. ⚠️ `L1 ≥ 1,5 pF` u předstopu nic
  nerozlišuje (pod tlakem L1 ≈ 2,0 pF hned od otevření) – rozhoduje podíl.
  14 min 02 s od vložení lahvičky. **Potom zpomaleno nasávání a předtlak na
  rychlost tlačení** (`AIR_FILL_SPEED_FACTOR 1`, `PRECOMP_SPEED_FACTOR 1`,
  odhad +8,5 min) a indikátor na OLED **4×4 px** (y 60–63).
- **Volba náplně lahvičky (jen displej):** u výzvy `VLOZ LAHVICKU` napsat
  `25` (nebo `10`) + Enter, klávesy 10 ml / „20 ml" = 10 / 25 ml; výchozí 10.
  Pro 25 ml je `residual` po 1. vytlačení 16 %.
- **Chyby za běhu jsou obnovitelné (21. 12.):** skok C1, hladina pod
  horním prstencem na startu a porucha FDC1004 → motory stojí, pacient
  izolován, lahvička odtlakována, `ST_ERROR` s výzvou; **Enter = pokračovat**:
  znovu vyrovnání → nasátí → klid s kontrolou → tlačení. Při opakování
  neplatí start `L3/L1 ≥ 0,60` (hladina může být po přerušení níž); je-li
  v klidu už `L3/L1 ≤ 0,37`, tlačení se vynechá (rovnou měření a roztok).
  Porucha senzoru: před pokračováním reinicializace FDC1004 (`cap_.begin()`,
  krátce blokuje, jen s izolovaným pacientem a stojícími motory). Během
  dávky roztoku se porucha senzoru ohlásí až po dávce. Neobnovitelné
  zůstávají: málo roztoku, `ST_ALARM_EXCESS_AIR`, nouzový STOP.
- **Papírová samolepka na ~60 % obvodu, natočení lahvičky náhodné.**
  Prstence (téměř celý obvod) vidí vždy podobný podíl samolepky a v C3/C1
  se vliv vykrátí – v testu 6 (náhodné vkládání) plató C3/C1 0,54–0,57,
  vložení prázdné lahvičky C1 ±0,006 pF. **Svislá elektroda** (úzký proužek)
  může být samolepkou zakrytá celá nebo vůbec → její **absolutní hodnota
  se nesmí používat**; jen relativní změny v rámci běhu (např. skok).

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

## Kapacitní snímání hladiny (FDC1004) – stav HW

Snímací sestava je **fyzicky osazena** a připojena na I2C (A4/SDA, A5/SCL,
adresa `0x50`) paralelně s OLED.

### Skutečné zapojení vývodů FDC1004

| Vývod | Připojeno | Účel |
|-------|-----------|------|
| **CIN1** | **spodní** prstenec, od 26. 11. **plně kruhový** | hlídání **spodní kritické hladiny** |
| **CIN2** | nepoužito – svislá elektroda **odebrána 26. 11.** (signál 0,1–0,4 pF za tlačení, pohyb hladiny neukazovala) | – |
| **CIN3** | **horní** prstenec, stejného typu jako CIN1, od 26. 11. **plně kruhový** | hlídání **horní kritické hladiny** |
| **SHLD1** | opletení **všech** koaxiálních kabelů | aktivní stínění kabeláže |
| **SHLD2** | plošné elektrody naproti sobě, **nad oběma** kruhovými elektrodami | **aktivní shield** snímacího prostoru |
| CIN4 | nepoužito | volné |

> ⚠️ **Elektrické přiřazení se od testu 5 liší od popisků:** dotykový test
> (prst na elektrodě přebije kanál na 16 pF) opakovaně ukazuje spodní
> prstenec → CIN2, svislá → CIN3, horní prstenec → CIN1, přestože vizuálně
> je zapojení podle tabulky výše. Příčina zatím nenalezena. Testovací
> sketch `tools/level_stop/` to řeší mapou kanálů; produkční firmware musí
> mít stejnou mapu a ověřovat ji dotykovým testem, ne popisky.

### Geometrie elektrod (svisle, shora dolů)

```
SHLD2   plošné elektrody (aktivní shield)
CIN3    horní prstenec      2 mm
        mezera              4 mm
CIN1    spodní prstenec     2 mm
```

> **Proč dva prstence:** samotný CIN1 nedává při průchodu hladiny zlom, ale
> pozvolnou rampu (viz `tools/air_push_profile/ANALYZA.md`) a jeho pokles je
> zatížený tlakovým artefaktem. Dva prstence **stejného typu** těsně nad sebou
> by měly mít korelované pomalé/tlakové artefakty, takže rozdílový signál
> `C1 − C3` by měl ukázat ostrý příznak lokalizovaný do okna mezi prstenci –
> bez kalibrace kapacita↔objem. Kombinace `C1 − k·C2` (různé typy elektrod)
> naopak **nefunguje**: žádné stabilní `k` neexistuje, korelace rychlé složky
> mění mezi cykly i znaménko.
>
> **Výsledek testu 3** (`tools/air_push_profile/ANALYZA_TEST3.md`): ostřejší
> hranu rozdíl nedává, ale přechod C3 předchází přechodu C1 o stálých
> 5,3 ± 0,3 ml vytlačeného vzduchu (vnitřní měřítko bez kalibrace).
>
> **Oprava po testu 4:** nárůst o +2,5 až +4 pF **není** artefakt pacientské
> cesty ani tlaku – zůstává i v klidu s uzavřeným pacientem a odvzdušněnou
> lahvičkou. Je to **stav hladiny**: dokud hladina sahá k `SHLD2`, kapalina
> je buzená stíněním a prstence ji téměř nevidí (C ≈ 3,0 pF); pod spodní
> hranou `SHLD2` zakrytý prstenec vystoupá (~5,5–7 pF), odkrytý spadne na
> podlahu (~2,0–2,4 pF). Pacientský ventil to mění jen o ~0,6 pF.
> Mezi prstenci je `C1 − C3` = +3,4 až +4,8 pF, jinde ≤ +1 pF.
> Relativní detekce `δ = (C1 − C3)/(C1 − F3)` se testuje v
> `tools/level_stop/TEST5.md` (cíl: zastavit hladinu vždy mezi prstenci).
>
> **Profily testu 5** (`tools/level_stop/ANALYZA_TEST5.md`, 5 cyklů, různá
> náplň): průběh se mezi cykly kryje, rozestup přechodů 6,05 ± 0,11 ml
> vzduchu (≈ 1 ml **vzduchu**/mm). Mezera 4 mm je **~2,7 ml roztoku**
> (podle změřené výšky hladiny 0,67 ml/mm; odhad pozorováním ~2 ml) –
> vzduch : roztok ≈ 1,5 : 1 (stlačení plynu), objem roztoku se z osy
> vzduchu odvozovat nedá. Hladina je mezi prstenci, když **δ ≥ 0,95** (plató
> ~1,0–1,15) a **pojistka C1** ještě nezasáhla. Práh 0,7 zastavuje ve
> středu horního prstence (příliš brzy); δ = 0,95 nechává 4,0 ± 0,2 ml
> rezervu do pojistky.
>
> ⚠️ δ v testu 5 používá F3 naučené v 1. cyklu – **v aplikaci učení mezi
> cykly nebude.** Bez učení (každý běh zvlášť) dává obě hranice okna podíl
> **C3/C1**: v mezeře plató ≈ 0,40, pod **0,45** na horním okraji mezery
> (+0,08 ± 0,22 ml), nad **0,50** při vstupu do spodního prstence.

### Poznatky z měření (test 1 a 2, `tools/air_push_profile/`)

- Profil C1 proti vytlačenému vzduchu: 0–6 ml **stoupá** (tlak), 7–14 ml rampa
  ≈ −0,045 pF/ml (nejopakovatelnější veličina, ±5 %), pak podlaha.
- Celkový pokles C1 na podlahu je jen **9–14 %** – `CAP_CRITICAL_PERCENT 15`
  v `config.h` se proto **nedosáhne**, prahová detekce je nepoužitelná.
- Šum je 1/f a mechanický (ne od motorů) – průměrováním neklesá jako 1/√N.
- **Doběh** (kapalina teče k pacientovi i po zastavení motoru) je řízen
  zbytkovým přetlakem. Okamžité zavření pacientského ventilu ho eliminuje
  (ověřeno testem 2); přetlak se pak projeví jen malým skokem hladiny
  **nahoru** při dalším otevření – bezpečný směr. Produkční postup proto má
  být: detekce → **ihned** `PATIENT_VALVE_ISOLATE` → teprve pak odtlakování
  `AIR_VALVE_VIAL_TO_FILTER`. *(V `state_machine.cpp` od převodu detekce
  hladiny – `FLUID_DRAIN_MS` zrušen.)*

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
    ST_WAIT_READY,       // osazeno, START spustí kalibraci (objem lahvičky se
                         // nezadává – na řízení nemá vliv, náplň 6–20 ml)
    ST_CALIBRATING,      // kalibrace senzoru = suché hodnoty v PRÁZDNÉ studně

    // Fáze 1 – jednorázová, sjednocená pro 10 ml i 25 ml
    ST_P1_PUSH_AIR,      // 1a: tlačení do předstopu (L3/L1 <= 0,80), pak
                         // 1b: od plné stříkačky do kritické hladiny (4 ml)
    ST_P1_EQUALIZE,      // vyrovnání tlaku přes filtr (nutné doplnění vzduchu)
    ST_P1_FILL_AIR,      // nasátí dalšího vzduchu do stříkačky z atmosféry
    ST_P1_ADD_SALINE,    // přidání 3 ml fyziologického roztoku

    // Iterativní cyklus – opakuje se ITER_COUNT×, plus závěrečné vytlačení
    ST_ITER_EQUALIZE,    // vyrovnání přetlaku přes vzduchový filtr
    ST_ITER_FILL_AIR,    // doplnění vzduchové stříkačky z atmosféry na plný
                         // objem (nikdy víc, než stříkačka pojme)
    ST_ITER_PUSH_AIR,    // vytlačení kapaliny do pacienta až na kritickou hladinu;
                         // pokud nestačí nasátý objem, opakuje se
                         // ST_ITER_EQUALIZE → ST_ITER_FILL_AIR stejně jako ve Fázi 1
    ST_ITER_ADD_SALINE,  // přidání 3 ml fyziologického roztoku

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
- ⚠️ Hlídání stagnace hladiny (ucpaná jehla) **zatím není** – svislá elektroda odebrána, kapacitou z prstenců nejde (nad elektrodami signál stojí, v pásmu prstenců šum předstírá pohyb). Spolehlivé řešení = tlakový senzor na I2C (zatím není). Do té doby obsluha hlídá tok vizuálně, limit `MAX_AIR_REFILLS` = 3
- ✅ Počet cyklů doplnění vzduchu (`ST_P1_EQUALIZE`/`ST_ITER_EQUALIZE` → `ST_P1_FILL_AIR`/`ST_ITER_FILL_AIR`) se počítá **jak ve Fázi 1, tak v každé jednotlivé iteraci zvlášť**; po překročení `MAX_AIR_REFILLS` bez dosažení kritické hladiny → `ST_ALARM_EXCESS_AIR` (chování jako `ST_EMERGENCY_STOP`, indikuje možnou netěsnost systému)
- ✅ **O ukončení tlačení rozhoduje výhradně detekce změn kapacity** (FDC1004), nikdy objem vytlačeného vzduchu. Vzduch je jen hnací médium; vazba mezi vytlačeným vzduchem a hladinou v lahvičce není stálá (stlačitelnost, tlak v celém systému, měnící se tlak u pacienta). Objem se proto **neučí ani neopakuje** z předchozí iterace – ani po úspěšné detekci v ředicím cyklu se nesmí jen „aplikovat stejné množství vzduchu"
- ✅ Objem vzduchu ve stříkačce se sleduje (čítáním kroků) **jen kvůli správnému plnění stříkačky**: poznat, že dochází a je třeba doplnit, a při nasátí **nikdy nepřekročit kapacitu** (`VOL_AIR_SYRINGE_MAX_ML` = 10 ml, výchozí stav plná) – nasátí doplní stříkačku nejvýš na plný objem

---

## Absolutní zákazy (platformové)

- ❌ **Nikdy nepoužívej `String` třídu** – fragmentuje heap
- ❌ **Nikdy nepoužívej `delay()`** v `loop()` ani v ISR
- ❌ **Nikdy nedynamicky alokuj paměť** (`new`, `malloc`)
- ❌ **Nikdy nepřekračuj 80 % flash** ani **70 % SRAM**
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
├── radiopharmaceutical-pump.ino  # setup() a loop(), žádná logika
├── config.h                      # všechny konstanty a pin definice
├── state_machine.h / .cpp        # hlavní stavový automat
├── stepper.h / .cpp              # řízení krokových motorů
├── servo_valve.h / .cpp          # řízení ventilů servomotory
├── capacitive.h / .cpp           # FDC1004 kapacitní senzor (3 kanály v pF)
├── level_detector.h / .cpp       # detekce kritické hladiny (čistá logika, i na PC)
├── display.h / .cpp              # OLED displej
├── keyboard.h / .cpp             # 5-tlačítková klávesnice (10ml, 20ml, START, PAUSE, STOP)
├── encoder.h / .cpp              # rotační enkodér
├── logger.h / .cpp               # sdílené heslovité logování (Serial + OLED)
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
| — (vlastní driver) | `capacitive.cpp` | FDC1004 přímo přes Wire (3 kanály, REPEAT 400 S/s, čtení po 50 ms) |

> Externí knihovny (U8g2, FDC1004, Servo) se **nepoužívají** – nahrazeny
> vlastními minimálními drivery bez `String`/`malloc` a bez závislostí.
> Serva na D9/D10 jsou vázána na Timer1 – **piny nelze přesunout**.

---

## Logování – Serial + OLED současně

Každá významná akce se vypisuje **heslovitě** (krátce) na obě výstupní zařízení
najednou – sériovou linku (ladění) i OLED (obsluha). Aby se řetězcové literály
nezdvojovaly ve flash, používá se **jedna tabulka zpráv v PROGMEM** a společná
funkce, ne oddělené `Serial.print` / OLED volání s duplicitním textem.

Příklady zpráv (heslovitě, čeština, max ~20 znaků kvůli šířce OLED řádku):
`Pohyb ventilu 1`, `Aplikace vzduchu`, `Pohyb ventilu 2`, `Nasáti vzduchu`,
`Aplikace H2O`, `Aplikace pacientovi`, `Kalibrace...`, `PAUSE - kontrola`, `STOP`.

```cpp
enum LogMsg : uint8_t { LOG_VALVE1_MOVE, LOG_AIR_PUSH, LOG_VALVE2_MOVE, /* ... */ };

void logEvent(LogMsg msg) {
    // interně: jeden PROGMEM řetězec na zprávu, vypsat na Serial i OLED
}
```

OLED (128×64, U8g2 v **page buffer módu** – viz sekce SRAM) zobrazuje aktuální
akci, případně několik posledních řádků jako jednoduchý log. Obsah konkrétních
obrazovek dořešíme později – zatím stačí, že mechanismus logování je sdílený
a nezávislý na tom, zda je klávesnice/enkodér fyzicky připojen.

### Ovládání přes Serial Monitor (do dodání klávesnice)

`serial_input.cpp`, čte se po řádcích (Serial Monitor musí posílat konec
řádku – „Newline" nebo „Both NL & CR"):

| Vstup | Význam |
|---|---|
| Enter (prázdný řádek) | potvrzení výzvy `>>>` (jako START) |
| `k` | krokovací režim zap/vyp (`STEP_MODE_DEFAULT 1` = zapnut) |
| `?` | výpis stavu (stav, vzduch, roztok, C1/C3, suché hodnoty) |
| `p` / `x` | PAUSE/PLAY / nouzový STOP – **hned na znak**, bez Enteru |

Výpis: řádky `# …` popisují, co systém právě dělá, `>>> …` čeká na Enter.
Krokovací režim čeká před každým krokem procesu (vyrovnání, nasátí,
tlačení, roztok) **jen ve Fázi 1**; od první iterace běží proces sám
(krokování se vypne, `k` ho lze znovu zapnout); doplnění vzduchu uprostřed
tlačení se nepotvrzuje nikdy (lahvička pod tlakem); závěrečné vytlačení
se vypisuje jako `[Zaverecne vytlaceni]` – vždy jen **mezi** kroky, s izolovaným pacientem
a stojícími motory; PAUSE/STOP a hlídání senzoru běží i během čekání.
Obrazovky OLED se doladí později.

> Klávesnice a enkodér zatím nejsou fyzicky dostupné. Kód se proto píše
> výhradně proti pinům z `config.h` (třídy `Keyboard`/`Encoder`) – po zapojení
> reálného hardwaru se neupravuje logika, jen se ověří, že fyzické zapojení
> odpovídá pinům v `config.h`.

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

## config.h – šablona

```cpp
#pragma once

// === PINY – ENKODÉR ===
#define PIN_ENC_CLK      2
#define PIN_ENC_DT       3
#define PIN_ENC_BTN      8

// === PINY – KROKOVÉ MOTORY ===
#define PIN_AIR_STEP     4
#define PIN_AIR_DIR      5
#define PIN_SAL_STEP     6
#define PIN_SAL_DIR      7
#define PIN_STEPPER_EN   A3   // nENBL obou DRV8825, sdíleno, aktivní LOW

// === PINY – SERVA ===
#define PIN_SERVO_PATIENT  9
#define PIN_SERVO_AIR     10

// === PINY – KLÁVESNICE (5 tlačítek, 6 pinů celkem – HW zatím nedodán) ===
#define PIN_KEY_10ML     11
#define PIN_KEY_20ML     12
#define PIN_KEY_START    13
#define PIN_KEY_STOP     A0   // nouzový STOP – 2. stupeň
#define PIN_KEY_PAUSE    A1   // PAUSE/PLAY – 1. stupeň
#define PIN_KEY_COMMON   A2   // 6. pin dle návrhu klávesnice – upřesnit po dodání HW

// === PINY – I2C (fixní pro Uno) ===
#define PIN_SDA          A4
#define PIN_SCL          A5

// === PACIENTSKÝ VENTIL – SÉMANTIKA STAVŮ (výchozí hodnoty, přepsatelné z EEPROM) ===
// Pozor: servo 0° NENÍ bezpečná izolační poloha (viz sekce Ventily výše)
#define PATIENT_VALVE_OPEN_DEFAULT        XX   // V<->P spojeno (tlačení k pacientovi)
#define PATIENT_VALVE_ISOLATE_DEFAULT     YY   // V<->C spojeno, pacient izolován (KLIDOVÝ STAV)
// Poloha P<->C se v kódu nesmí nikdy definovat ani použít.

// === VZDUCHOVÝ VENTIL – SÉMANTIKA STAVŮ (výchozí hodnoty, přepsatelné z EEPROM) ===
#define AIR_VALVE_SYRINGE_TO_VIAL_DEFAULT    XX   // S<->V spojeno (tlačení vzduchu do lahvičky)
#define AIR_VALVE_SYRINGE_TO_FILTER_DEFAULT  YY   // S<->F spojeno (nasátí vzduchu z atmosféry)
#define AIR_VALVE_VIAL_TO_FILTER_DEFAULT     ZZ   // V<->F spojeno, stříkačka izolována (KLIDOVÝ STAV)

// === EEPROM – ADRESY (uint8_t úhel na hodnotu) ===
#define EEPROM_ADDR_VALID_FLAG        0   // magická hodnota – rozlišuje "první spuštění"
#define EEPROM_ADDR_PATIENT_OPEN      1
#define EEPROM_ADDR_PATIENT_ISOLATE   2
#define EEPROM_ADDR_AIR_SYR_TO_VIAL   3
#define EEPROM_ADDR_AIR_SYR_TO_FILT   4
#define EEPROM_ADDR_AIR_VIAL_TO_FILT  5

// === MECHANIKA ===
#define SCREW_PITCH_MM         8.0f   // mm na otáčku trapézové tyče
#define STEPS_PER_REV        200      // kroků na otáčku (1,8°/krok)
#define MICROSTEP_DIV         16      // mikrokrokování driveru
#define STEPS_PER_MM  ((STEPS_PER_REV * MICROSTEP_DIV) / SCREW_PITCH_MM)

// === OBJEMY (ml) ===
#define VOL_AIR_SYRINGE_MAX_ML  10.0f
#define VOL_SAL_TOTAL_ML       30.0f
#define VOL_SAL_ITER_ML         4.25f  // dávka roztoku na 1 krok (zbytek ~4,15 ml -> ředění ~1/2)
#define VOL_REMAIN_CRITICAL_ML  3.0f   // kritický zbytkový objem v lahvičce
#define ITER_COUNT               9

// === BEZPEČNOSTNÍ LIMITY ===
#define MAX_AIR_REFILLS          3    // max. počet doplnění vzduchu (Fáze 1 i každá
                                       // iterace zvlášť) před vyhlášením ST_ALARM_EXCESS_AIR

// === KALIBRACE ===
#define CALIBRATION_DURATION_MS 10000  // celková doba kalibrace kapacitního senzoru

// === KAPACITNÍ SENZOR ===
#define FDC1004_ADDR          0x50
#define CH_LOWER_CIN           1   // spodní prstenec (dotykové testy 14–17)
#define CH_UPPER_CIN           3   // horní prstenec
// Detekce hladiny: LVL_* (podíl L3/L1 0,37, šablona 0,40, aktivace 0,85, ...)
// a předtlak PRECOMP_* – viz skutečný config.h

// === BAUD RATE ===
#define BAUD_RATE           115200   // kvůli zápisu vzorků
```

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
