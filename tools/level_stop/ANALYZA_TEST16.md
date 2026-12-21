# Analýza testu 16 (21. 12. 2026, 11:09–11:22)

Pevný práh `L3/L1 ≤ 0,47`, 5 × 10 ml, zrychlené pauzy (jako produkce),
mapa spodní = CIN1 / horní = CIN3, suché hodnoty C1 1,689 / C3 1,745 pF.

## Výsledky

| cyklus | start L3/L1 | doplnění vzduchu | L3/L1 při stopu | L3/max L3 | výška [mm] | zbytek [ml] |
|---|---|---|---|---|---|---|
| 1 | 0,858 (L1 jen 0,60 pF) | 0 | 0,460 | 0,579 | 8,5 | 4,33 |
| 2 | 0,905 | 1 | 0,468 | 0,586 | 8,9 | 4,60 |
| 3 | 0,898 | 1 | 0,457 | 0,572 | 8,6 | 4,40 |
| 4 | 0,904 | 1 | 0,463 | 0,577 | 8,6 | 4,40 |
| 5 | 0,904 | 1 (před aktivací) | 0,463 | 0,571 | 8,6 | 4,40 |

(zbytek z `V = (h − 2,0) / 1,5`)

- **8,64 ± 0,15 mm (8,5–8,9), zbytek ≈ 4,43 ml** – o **0,64 mm (≈ 0,43 ml)
  nad cílem** 8,0 mm. Opakovatelnost stejná jako v testu 15 (±0,14 mm).
- Vždy zastavil podíl, kontrola shody vždy OK, žádné předčasné zastavení.
  Zrychlené pauzy výsledek nezhoršily.
- Cyklus 1: start L1 jen 0,60 pF (ostatní 1,56–1,66) – lahvička patrně
  jinak usazená / jiná náplň; na bod zastavení to vliv nemělo.

## Citlivost na práh

| zdroj | r | výška [mm] |
|---|---|---|
| test 15 (dnes ráno) | 0,57 | 9,14 |
| test 16 | 0,47 | 8,64 |
| test 14 (18. 12.) | 0,57 | ≈ 8,6 (interpolace) |
| test 14 (18. 12.) | 0,47 | ≈ 7,7 (interpolace) |

- Dnešní sklon jen **≈ 5 mm na jednotku r** (test 14: 8,6 mm, lokálně
  7–10 mm). Posun proti testu 14 roste: +0,55 mm při 0,57, +0,95 mm při 0,47.
  Tvar křivky se mezi dny liší – rozdíl dní je teď **hlavní chyba**,
  opakovatelnost v rámci dne je ±0,15 mm.
- Pro 8,0 mm: podle dnešního sklonu r ≈ 0,34, podle tvaru testu 14
  posunutého o +0,95 mm r ≈ 0,40 → **test 17 s r = 0,37** (předpověď
  7,9–8,2 mm).

## ⚠️ Pro převod do produkce

Produkční záloha – šablona `L3 ≤ 0,65 × max L3` (`LVL_STOP_C3_FRAC`) – by
v testu 16 zasáhla **dřív než podíl** (L3/max při stopu 0,57–0,59). Při
nižším r je to ještě výraznější. Při převodu se musí šablona snížit pod
hodnotu, kterou podíl dosahuje (podle testu 17), nebo ponechat jen jako
zápis.
