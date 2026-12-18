# Test 15 – opakovatelnost prahu podílu r = 0,57

## Proč

Test 14 (`ANALYZA_TEST14.md`): výška hladiny po zastavení roste s prahem
podílu plynule, `h ≈ 3,77 + 8,57·r` mm. Cíl 8,7 mm → **r = 0,57**.
Každý práh ale proběhl jen jednou – test 15 ověří opakovatelnost a start
z menší náplně (začátek tlačení v iteraci). Inkoust se netestuje (mění
smáčivost ošetřeného skla).

## Sketch

`tools/level_stop/level_stop.ino` – výchozí nastavení už odpovídá testu 15:
pevný práh `r = 0,57`, 8 cyklů, mapa spodní = CIN1 / horní = CIN3.
Výzva sama řekne, jakou lahvičku vložit:

- cykly **1–5: 10 ml**
- cykly **6–8: 7 ml** (zbytek ~4,2 ml + 4,25 ml roztoku)

## Postup

1. Nahrát sketch, Serial Monitor **115200 Bd**, log do souboru.
2. `m` – prst na spodní prstenec → **C1** = 16 pF, na horní → **C3**.
3. `t` (vzduchová stříkačka plná), `i` (kontrola: `r=0.57`, `cykly=8`).
4. `g` – suché hodnoty v prázdné studně, pak 8 cyklů podle výzev.
5. Po každém zastavení a 30 s klidu změřit výšku hladiny, poslat číslo.
6. Hladina pod **7 mm** → další cykly nespouštět (`x`).
7. Log poslat jako soubor.

## Očekávání

8,7 ± 0,3 mm u 10 ml i u 7 ml. Pak převod do produkce: mapa CIN1 spodní /
CIN3 horní, `LVL_STOP_Q_MAX 0,57`, šablona jen zápis.
