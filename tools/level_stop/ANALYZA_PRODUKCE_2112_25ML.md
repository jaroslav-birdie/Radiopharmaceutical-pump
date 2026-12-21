# Analýza produkčního běhu 21. 12. 2026 15:31 – lahvička 25 ml, Fáze 1a/1b

Log: `logy/produkce_2112_1531_25ml.txt`. Grafy: `img_25ml/`. Skripty:
`analyza/produkce_2112.py <log> img_25ml logy/produkce_2112_1402.txt 25` a
`analyza/faze1a.py`. Přehrání: `analyza/replay.cpp`.

Firmware s rozdělenou Fází 1 (předstop 1a, dotlačení 1b), pojistkou po
doplnění vzduchu a indikátorem na OLED. Lahvička byla **předplněná na 25 ml**,
automatický běh bez zásahu, výška hladiny se měřila jen **na konci:
8,0 mm** (≈ 4,0 ml).

## Výsledek

| | tento běh (25 ml) | běh 14:35 (10 ml) | běh 14:02 (10 ml, výšky) |
|---|---|---|---|
| zastavení podílem | **13 / 13** | 13 / 13 | 13 / 13 |
| L3/L1 při stopu | **0,362 ± 0,006** (0,354–0,370) | 0,359 ± 0,006 | 0,362 ± 0,004 |
| L3/max při stopu (šablona 0,40) | 0,454–0,550 | 0,454–0,509 | 0,459–0,484 |
| výška | **8,0 mm po posledním vytlačení** | – | 7,98 ± 0,09 mm |
| doplnění vzduchu | 2× ve Fázi 1a, jinde 0 | 1× ve Fázi 1 | 1× ve Fázi 1 |
| od vložení lahvičky do HOTOVO | **14 min 02 s** | 11 min 55 s | – |

Bod zastavení je stejný jako v běhu 14:02 s měřenými výškami (8,0 mm),
nezávisle na náplni 25 ml (obr. 6). Přehrání přes produkční detektor:
předstop i všech 13 zastavení na **stejném vzorku** jako v logu.

## Fáze 1a – předvytlačení 25 ml (obr. 9, 10)

- Klid na startu: L1 1,36 / L3 1,19 pF, L3/L1 0,877 – hladina nad `SHLD2`,
  signál malý, kontrola lahvičky (≥ 0,25 pF) s rezervou.
- Předtlak + 3 tlačení: **7 + 10 + 10 ml − 7,3 ml zbytek = 19,7 ml** při
  tlačení, s předtlakem 22,7 ml vzduchu (obr. 6 vpravo dole).
- **Obě doplnění vzduchu proběhla na plató** (okno L3/L1 ≈ 0,92 a 0,90),
  daleko od prahu – přesně to, co rozdělení mělo zajistit.
- **Předstop** po 86 s tlačení: okno L3/L1 0,797, L1 2,81 pF, L3/max 0,954;
  ve stříkačce zůstalo 7,3 ml. Plató před sestupem drželo L3/L1 ≥ 0,877
  (10 ml běhy: ≥ 0,870–0,879) → rezerva k prahu 0,80 ≈ 0,07, žádné
  předčasné předvytlačení.
- ⚠️ **Hlídání `L1 ≥ 1,5 pF` nic nerozlišuje:** s otevřeným pacientem pod
  tlakem je L1 ≈ 2,0 pF už v prvním okně (v klidu 1,36), u 10 ml i 25 ml.
  Předstop proto drží jen podíl – a ten na plató 25ml lahvičky stál stejně
  jako u 10 ml. Pojistka nevadí, ale na vysoký sloupec kapaliny nespoléhat.
- Předstop nastává u obou náplní na začátku sestupu (L3/max 0,93–0,95).

## Fáze 1b – dotlačení

- Klid po odtlakování a nasátí: L3/L1 **0,748** (iterace 0,80–0,89) –
  hladina o něco níž než na startu iterací (8,25 ml); kontrola 0,60 se
  v 1b nepoužívá, i tak by prošla.
- Předtlak 3 ml + tlačení **3,4 ml** do stopu (iterace 4,6–5,3 ml), ve
  stříkačce zbylo 3,6 ml → **bez doplnění**, rezerva ≥ 3,6 ml.
- Stop podílem 0,360, L3/max 0,550 (nejvyšší v běhu – start níž na sestupu,
  maximum L3 z kratšího plató). Šablona 0,40 s rezervou.

## Iterace a závěrečné vytlačení

Shodné s 10ml běhy: start L3/L1 0,80–0,89, stop 0,354–0,370, tlačení
22–23 s, spotřeba 7,6–8,3 ml vzduchu včetně předtlaku, žádné doplnění.
Šum při tlačení I5–I6 a I11 vyšší (C1 0,26–0,32 pF), bez vlivu (obr. 7).

## Časy (obr. 1, 2)

| úsek | doba |
|---|---|
| Fáze 1a (2 doplnění) | 132,9 s |
| Fáze 1b + roztok | 42,0 s |
| iterace 1–11 | 51,6–56,7 s |
| závěrečné vytlačení + naplnění | 56,3 s |
| **celkem od vložení lahvičky** | **14 min 02 s** |

Nasátí 10 ml trvalo ≈ 11,7 s místo 10 s (4× rychlost): při periodě kroku
0,5 ms zpomalují motor čtení FDC1004 a vynucené posuny indikátoru.

## Displej

Obsluha u výzvy jen potvrdila (náplň zůstala **10 ml**), proto `residual`
po 1. vytlačení ukazoval 40 % místo **16 %** (4 / 25). Pro 25ml lahvičku
napsat `25` + Enter. Skutečný zbytek po závěrečném vytlačení (4 ml,
ředění 4 / 8,25 na iteraci): ≈ 0,0027 % původní aktivity.

## Změny po tomto běhu (21. 12.)

- **Nasávání vzduchu a předtlak zpomaleny na rychlost tlačení**
  (`AIR_FILL_SPEED_FACTOR 1`, `PRECOMP_SPEED_FACTOR 1`, dřív 4×). Odhad
  prodloužení: nasátí ~8 ml +22 s, předtlak +8 s na cyklus, Fáze 1a
  (20 ml) +58 s, závěrečné naplnění +24 s → celkem **≈ +8,5 min**
  (25 ml ≈ 22,5 min, 10 ml ≈ 20 min). Perioda kroku je teď všude ≈ 2 ms,
  indikátor se vejde do mezer mezi kroky.
- **Indikátor 4 × 4 px** (y 60–63) místo 2 × 2.

## Neověřeno

- Výšky po jednotlivých zastaveních s 25ml lahvičkou (měřena jen konečná,
  8,0 mm).
- Vliv pomalejšího předtlaku na start detekce (pacient se otevírá až po
  předtlaku, detektor dřív neběží – očekává se beze změny).
