# Analýza produkčního běhu 21. 12. 2026 16:18 – 10 ml, pomalé nasávání a předtlak

Log: `logy/produkce_2112_1618_10ml_slower.txt`. Nahraný soubor obsahoval
nejdřív znovu celý běh 25 ml z 15:31 (bajtově shodný s
`logy/produkce_2112_1531_25ml.txt`), uložena je jen nová část od 16:18.
Grafy: `img_slower/`. Skripty:
`analyza/produkce_2112.py <log> img_slower logy/produkce_2112_1402.txt 10`,
`analyza/faze1a.py` (obr. 10, srovnání s 14:02 a 25 ml). Přehrání:
`analyza/replay.cpp`.

Firmware: Fáze 1a/1b, **nasávání vzduchu i předtlak rychlostí tlačení**
(1 ml / 4 s, dřív 4×), povinná volba náplně (zadáno `10`), indikátor 4×4 px.
Automatický běh bez zásahu, výšky hladiny se neměřily.

## Výsledek

| | tento běh (10 ml, pomalu) | běh 15:31 (25 ml) | běh 14:35 (10 ml) | běh 14:02 (10 ml, výšky) |
|---|---|---|---|---|
| zastavení podílem | **13 / 13** | 13 / 13 | 13 / 13 | 13 / 13 |
| L3/L1 při stopu | **0,361 ± 0,006** (0,354–0,370) | 0,362 ± 0,006 | 0,359 ± 0,006 | 0,362 ± 0,004 |
| L3/max při stopu (šablona 0,40) | 0,456–0,556 | 0,454–0,550 | 0,454–0,509 | 0,459–0,484 |
| doplnění vzduchu | **0** | 2× ve Fázi 1a | 1× ve Fázi 1 | 1× ve Fázi 1 |
| od vložení lahvičky do HOTOVO | **20 min 16 s** | 14 min 02 s | 11 min 55 s | – |

Přehrání přes produkční detektor: předstop i všech 13 zastavení na
**stejném vzorku** jako v logu. Bod zastavení se nezměnil (obr. 6) –
podle běhu 14:02 s měřenými výškami odpovídá 8,0 mm (4,0 ml).

## Fáze 1a – předvytlačení (obr. 9, 10)

- Klid na startu: L1 2,40 / L3 2,19 pF, L3/L1 **0,910** – vyšší absolutní
  signál než 14:02 (2,20 / 2,02) a 14:35 (1,68 / 1,49): hladina blíž pod
  `SHLD2`, lahvička zřejmě o něco méně plná (ruční plnění).
- Předtlak 3 ml + **4,4 ml** tlačení (20,4 s s otevřeným pacientem) →
  **předstop** L3/L1 0,798, L3/max 0,939, ve stříkačce zbylo 2,6 ml.
  Bez doplnění vzduchu. Pro srovnání předstop (emulovaný) 14:02 po
  ≈ 13 ml (s doplněním), 14:35 po ≈ 7,8 ml – spotřeba ve Fázi 1a závisí
  na tom, jak plná lahvička přijde, proto ji určuje jen podíl.
- Plató před sestupem L3/L1 ≥ **0,884** (14:02 0,870, 25 ml 0,875) –
  rezerva k prahu 0,80 ≈ 0,08, žádné předčasné předvytlačení.

## Fáze 1b – dotlačení

- Klid po odtlakování, vyrovnání a nasátí: L3/L1 **0,712** (25 ml: 0,748).
  Šum v klidu vyšší (sd C1 0,45 pF, iterace 0,06–0,24): hladina už je
  v pásmu prstenců, kde šum vzniká – v 1b se kontrola 0,60 nepoužívá, průměr
  2 s je i tak přesný na ≈ ±0,08 pF.
- Předtlak 3 ml + tlačení **3,3 ml** (15,8 s) do stopu, zbylo 3,7 ml →
  rezerva bez doplnění. Stop podílem 0,355, L3/max 0,556 (nejvyšší v běhu,
  maximum L3 jen z krátkého úseku – stejně jako u 25 ml).

## Iterace a závěrečné vytlačení

Start L3/L1 0,825–0,868, stop 0,354–0,370, tlačení 22–24 s, spotřeba
**7,9–8,3 ml** vzduchu včetně předtlaku (s rychlým předtlakem 7,6–8,3 ml),
žádné doplnění. **Pomalejší předtlak detekci neovlivnil** – pacient se
otevírá až po předtlaku a průběh od otevření je stejný. Šum při tlačení
(vf C1 0,13–0,30 pF) jako v předchozích bězích (obr. 7). Klid I1 má
nižší absolutní L (1,75 / 1,48 pF), podíl 0,847 je ale v normě.

## Časy (obr. 1, 2)

| úsek | doba | z toho nasátí | předtlak |
|---|---|---|---|
| Fáze 1a (bez doplnění) | 38,9 s | – | 13,3 s |
| Fáze 1b + roztok | 79,7 s | 33,4 s | 13,3 s |
| iterace 1–11 | 82,3–91,0 s | 28,8–36,9 s | 13,2–13,3 s |
| závěrečné vytlačení + naplnění | 115,3 s | 36,9 s (+ 35,1 s plnění) | 13,2 s |
| **celkem od vložení lahvičky** | **20 min 16 s** | | |

Odhad po zpomalení byl ≈ 20 min – sedí. Proti běhu 14:35 (11 min 55 s)
+8 min 21 s: nasátí ≈ +25 s a předtlak ≈ +10 s na cyklus, závěrečné
naplnění +25 s. Nasátí ≈ 8 ml trvá 33–37 s místo 32 s (motor ≈ 10 %
pomaleji než nominál – čtení FDC1004 a indikátor zdržují kroky, bez vlivu
na objem, kroky se jen pozdí).

Kdyby byla doba problém: zrychlit jen **nasávání** (S↔F, lahvička
zaslepena, s detekcí ani pacientem nesouvisí) ušetří až ≈ 6 min; předtlak
(≈ 2 min celkem) nechat pomalý.

## Displej

Náplň zadána `10` → `residual` po 1. vytlačení 40 %, dál ×0,5. Skutečný
zbytek po závěrečném vytlačení ≈ 0,007 % původní aktivity (obr. 8).

## Neověřeno

- Výšky po jednotlivých zastaveních v tomto běhu (neměřeny).
- 25ml lahvička s pomalým nasáváním (odhad ≈ 22,5 min).
