# Analýza testu 15 (21. 12. 2026, 09:23–09:55)

Pevný práh `L3/L1 ≤ 0,57`, 8 cyklů, mapa spodní = CIN1 / horní = CIN3,
suché hodnoty C1 1,689 / C3 1,746 pF (stejné jako v testu 14).

## Výsledky

| cyklus | náplň | start L3/L1 | L3/L1 při stopu | L3/max L3 | výška [mm] |
|---|---|---|---|---|---|
| 1 | 10 ml | 0,893 | 0,562 | 0,685 | 9,0 |
| 2 | 10 ml | 0,896 | 0,565 | 0,715 | 9,34 |
| 3 | 10 ml | 0,888 | 0,557 | 0,686 | 9,0 |
| 4 | 10 ml | 0,897 | 0,557 | 0,695 | 9,2 |
| 5 | 10 ml | 0,893 | 0,553 | 0,686 | 9,2 |
| 6 | 7 ml | 0,755 | 0,562 | 0,786 | 9,2 |
| 7 | 7 ml | 0,817 | 0,568 | 0,746 | 8,95 |
| 8 | 7 ml | 0,718 | 0,570 | 0,843 | 9,24 |

- **10 ml: 9,15 ± 0,15 mm, 7 ml: 9,13 ± 0,16 mm, celkem 9,14 ± 0,14 mm
  (8,95–9,34), zbytek ≈ 4,4 ml.** Opakovatelnost výborná, na náplni
  nezávislá; vždy zastavil podíl, kontrola shody vždy OK.
- Proti předpovědi z testu 14 (8,7 mm) o **+0,45 mm výš** – bezpečný směr.
  Test 14 měl pro r = 0,56 8,5 mm; posun mezi dny ≈ 0,5–0,6 mm (každé r
  v testu 14 jen jednou, odečet po 0,5 mm). Pro 8,7 mm podle dnešních dat
  r ≈ 0,52, podle testu 14 by ale 0,52 dalo ≈ 8,2 mm.
- Šum v klidu před tlačením **≈ 3× nižší** než v testu 14 (sd 0,05–0,07
  proti 0,15–0,17 pF).
- Start 7 ml: L3/L1 0,72–0,82, nad kontrolou startu 0,60; v cyklu 8
  zastavil podíl hned při aktivaci (podíl už blízko prahu) – správně.
- Šablona `L3 ≤ 0,65 × max` (produkční záloha) by v žádném cyklu
  nezasáhla dřív než podíl (L3/max při stopu 0,685–0,843).
