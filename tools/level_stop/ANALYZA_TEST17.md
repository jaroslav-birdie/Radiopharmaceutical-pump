# Analýza testu 17 (21. 12. 2026, 12:11–12:32)

Pevný práh `L3/L1 ≤ 0,37`, 5 × 10 ml, zrychlené pauzy, mapa spodní = CIN1 /
horní = CIN3, suché hodnoty C1 1,688 / C3 1,745 pF. **Nový, přesnější
způsob měření výšky hladiny** (obsluha: zatím nejlépe odpovídá skutečnosti).
(První běh stejného dne bez logu – 8,64 mm – měřen starým způsobem a
s nejistým sketchem, nepoužívat.)

## Pokus se zpětným ventilem (12:13–12:15)

Zpětný ventil v pacientské cestě ucpával tok → vytlačeno 20 ml vzduchu
(2 doplnění), hladina se nepohnula, **detektor správně nezastavil ani
neaktivoval** (žádné falešné zastavení), série přerušena ručně. V produkci
by tento stav ukončil `MAX_AIR_REFILLS` → `ST_ALARM_EXCESS_AIR`.
Zpětný ventil odstraněn – zpětný tok hlídá servo ventil pacienta.

## Výsledky

| cyklus | start L3/L1 | L3/L1 při stopu | L3/max L3 | výška [mm] | zbytek [ml] |
|---|---|---|---|---|---|
| 1 | 0,857 (L1 jen 0,66 pF) | 0,365 | 0,467 | 8,2 | 4,13 |
| 2 | 0,899 | 0,365 | 0,463 | 8,0 | 4,00 |
| 3 | 0,901 | 0,360 | 0,458 | 8,0 | 4,00 |
| 4 | 0,897 | 0,364 | 0,465 | 7,96 | 3,97 |
| 5 | 0,900 | 0,367 | 0,469 | 8,1 | 4,07 |

- **8,05 ± 0,10 mm (7,96–8,2) = zbytek 4,03 ± 0,07 ml – cíl 4,0 ml splněn.**
- Vždy zastavil podíl, kontrola shody vždy OK, každý cyklus 1 doplnění
  vzduchu (v cyklu 4 až po aktivaci – bez vlivu).
- Cyklus 1 má opět (jako v testu 16) nízký start L1 ≈ 0,6 pF – první
  lahvička série; na bod zastavení bez vlivu.
- Výšky testu 16 (8,64 mm) byly měřeny starým způsobem – rozdíl proti
  testu 17 je zčásti způsob měření, sklon výška/r z nich nevyvozovat.

## Pro produkci

- Stop `L3/L1 ≤ 0,37`.
- Šablona `L3 ≤ f × max`: při stopu 0,458–0,469 → produkční 0,65 by
  zastavila **příliš brzy**. Snížit na **0,40** (rezerva pod podílem,
  záloha při podcenění L1) nebo jen zápis.
- Mapa: spodní = CIN1, horní = CIN3.
- Neověřeno: start iterace (≈ 7 ml), jiný den (posun mezi dny).
