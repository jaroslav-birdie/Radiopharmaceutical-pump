# Analýza kompletního produkčního běhu 21. 12. 2026, 14:02–14:20

Firmware `3f463b3` s **`FLOW_S_PER_ML 4`** (tlačení 1 ml / 4 s, lokální změna obsluhy): 3 měření FDC1004 jako ve sketchi, stop `L3/L1 ≤ 0,37`,
šablona 0,40, pauza 5 s po roztoku, měřicí pauza (`LEVEL_MEASURE_PAUSE 1`).
Plná 10ml lahvička, **Fáze 1 + 11 iterací + závěrečné vytlačení = 13 tlačení**.
Běh doběhl až do `HOTOVO` bez jediné chyby, pauzy nebo doplnění navíc.

- log: `logy/produkce_2112_1402.txt`
- skript: `analyza/produkce_2112.py`
  (`python3 analyza/produkce_2112.py logy/produkce_2112_1402.txt img_produkce`)
- grafy: `img_produkce/`

Suché hodnoty: C1 1,689 / C3 1,745 pF. Shodují se s testem 17 (1,688 / 1,745)
i s během 13:16 (1,692 / 1,746).

## 1. Výsledek: výška hladiny po zastavení

![výsledky](img_produkce/obr6_vysledky.png)

| | F1 | I1 | I2 | I3 | I4 | I5 | I6 | I7 | I8 | I9 | I10 | I11 | Z |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| výška [mm] | 8,0 | 8,0 | 7,9 | 8,1 | 8,0 | 8,1 | 8,0 | 8,0 | 8,0 | 8,0 | 7,8 | 7,8 | 8,0 |
| L3/L1 klid (start) | 0,919 | 0,796 | 0,837 | 0,847 | 0,839 | 0,859 | 0,859 | 0,837 | 0,846 | 0,860 | 0,839 | 0,872 | 0,827 |
| L3/L1 při stopu | 0,367 | 0,354 | 0,364 | 0,359 | 0,368 | 0,365 | 0,359 | 0,368 | 0,364 | 0,360 | 0,366 | 0,361 | 0,357 |
| L3/max při stopu | 0,468 | 0,461 | 0,462 | 0,459 | 0,484 | 0,463 | 0,467 | 0,481 | 0,474 | 0,470 | 0,480 | 0,467 | 0,464 |
| vzduch ve stř. při stopu [ml] | 3,9 | 2,4 | 2,1 | 2,0 | 2,1 | 1,8 | 1,8 | 2,1 | 2,0 | 1,8 | 1,8 | 2,0 | 1,7 |

- **13 tlačení: 7,98 ± 0,09 mm (7,8–8,1) = zbytek 3,98 ± 0,06 ml.**
  Cíl 4,0 ml (8,0 mm) je splněn ve všech cyklech. Rozptyl je na úrovni
  odečtu (0,1 mm).
- Test 17: 8,05 ± 0,10 mm. Běh 13:16: 8,0–8,2 mm. Stejná populace.
- **Vždy zastavil podíl** (`KRITICKA HLADINA (podil)`). Šablona ani žádná
  záloha nezasáhla. Rezerva šablony: L3/max 0,46–0,48 proti prahu 0,40.
- Start iterace (≈ 8,25 ml v lahvičce) dává L3/L1 0,80–0,87. To je
  dostatečně nad prahem 0,60. Ve Fázi 1 (10 ml) je hodnota 0,92.
- Výšky nezávisí na pořadí cyklu ani na stavu stříkačky s roztokem
  (55,7 → 9,0 ml).

## 2. Průběh kapacit

![surové kapacity](img_produkce/obr3_cykly_surove.png)

**Typický cyklus** (50ms vzorky, čas od začátku klidu):

| čas | fáze | co se děje |
|---|---|---|
| 0–2 s | klid | obě kapacity 3,2–4,3 pF |
| 2–5,4 s | předtlak 3 ml | kapacity se téměř nemění, pacient je uzavřen |
| 5,4 s | otevření pacienta | skok obou kanálů nahoru o 0,5–1 pF (tlak) |
| dál | tlačení | C1 dál pomalu stoupá: spodní prstenec je ponořený a tlak roste. C3 nejdřív stojí (plató), asi 10 s před stopem začne klesat. Klesá, jak hladina odkrývá horní prstenec. |
| ≈ 28 s | stop | C3 ≈ 2,7 pF, C1 ≈ 4,6–5,2 pF |
| po stopu | odtlakování | obě kapacity spadnou o 0,3–1 pF, protože zmizí přetlak |

Pozorování:

- **Fáze 1** (10 ml, 81 s):
  - před doplněním vzduchu (0–37 s) se hladina k hornímu prstenci
    nedostala, C3 ≈ C1 (plató);
  - během doplnění (37–54 s, pacient uzavřen, lahvička pod tlakem) jsou
    hodnoty klidné;
  - po znovuotevření C3 klesá až do zastavení. Doplnění uprostřed tlačení
    detekci nenarušilo.
- **I1, 11 s:** krátká špička obou kanálů (+1 pF, 1 vzorek). Bez vlivu,
  okno 4,8 s ji rozpustí.
- **I1, po zastavení (≈ 29,5 s):** C3 vyletí na 6,5 pF a C1 spadne na
  1,8 pF. Je to při odtlakování a přejezdu ventilu, s izolovaným pacientem
  a vypnutou detekcí. Pravděpodobně jde o probublání nebo vlnu v lahvičce
  při uvolnění tlaku. Bez vlivu.
- **I6–I11 – výrazně vyšší šum** (viz obr. 7). Na průběhu detekce se
  neprojevil.

![detekce zarovnaná na stop](img_produkce/obr4_detekce_zarovnano.png)

Okno detektoru (8 košů × 12 vzorků = 4,8 s). Přepočet ze vzorků v logu
sedí se zapsanými hodnotami při stopu na ±0,005 pF, takže graf je skutečně
to, co viděl firmware.

- **L3** padá posledních ≈ 12 s před stopem lineárně, ve všech cyklech
  stejně strmě.
- **Podíl L3/L1** klesá z 0,80–0,87 na 0,37 za ≈ 12 s. To je
  ≈ 0,04 za 1 s, tedy ≈ 0,04 za 0,25 ml vzduchu. **Křivky všech 13 cyklů
  se v podstatě kryjí.**
- **Absolutní úroveň má dvě skupiny:**
  - L1 při stopu 3,3–3,4 pF: I2, I3, I5, I7, I11;
  - L1 při stopu 2,8–2,95 pF: ostatní cykly;
  - stejné rozdělení je i v klidu (L1 2,4–2,6 vs. 1,7–1,9 pF).

  Výšky obou skupin jsou stejné (7,98 vs. 7,97 mm). **Podíl tenhle rozdíl
  ±10 % úplně vykrátí** – přesně proto se rozhoduje podílem a ne
  absolutním prahem. Příčina dvou úrovní není jasná: lahvička se mezi
  iteracemi nehýbe, takže jde spíš o stav kapaliny u jehly nebo kapku na
  stěně po dávce roztoku. Na řízení nemá vliv.

![šablona bez času](img_produkce/obr5_sablona.png)

V souřadnicích „postupu hladiny“ (L3/max) leží podíl L3/L1 všech cyklů na
jedné přímce. Zastavení nastává vždy při L3/max ≈ 0,46–0,48, takže šablona
0,40 má rezervu ≈ 0,07. L1 je při stopu na svém maximu, protože hladina
8,0 mm je ještě uvnitř spodního prstence (5,5–8,5 mm).

## 3. Šum

![šum](img_produkce/obr7_sum.png)

| úsek | C1 klid [pF] | C1 tlačení [pF] |
|---|---|---|
| F1–I5 | 0,03–0,06 | 0,12–0,20 |
| I6–I11 | 0,12–0,35 | 0,13–0,42 (nejhorší I7 ≈ 14:12:45) |

- Šum je multiplikativní: cykly s vyšším signálem (skupina 3,4 pF) mají
  vyšší šum při tlačení.
- Zvýšení od I6 (≈ 14:11) se objevilo už v klidu a postupně odeznívá.
  Ukazuje na vnější vliv: pohyb nebo osobu u studny, kabeláž, serva.
  Doporučuji při dalším běhu poznamenat, co se kolem studny dělo.
- **I v cyklu I7 se šumem 0,4 pF zastavil podíl správně (8,0 mm).**
  Okno 4,8 s šum dostatečně potlačí. Skok C1 (záloha) se neozval.

## 4. Časy

![časová osa](img_produkce/obr1_casova_osa.png)

![doba cyklů](img_produkce/obr2_doba_cyklu.png)

**Celkem: 14:02:40,3 → 14:20:25,9 = 1066 s = 17 min 46 s.**

| | čas |
|---|---|
| příprava (výzvy, kalibrace 3 s, vložení lahvičky) | 24 s, z toho čekání na obsluhu 20 s |
| Fáze 1 | 118 s (stroj 97 s) |
| iterace 1–11 | 64–88 s (stroj 50–55 s) |
| závěrečné vytlačení + naplnění stříkačky | 70 s (stroj 54 s) |
| **čekání na obsluhu celkem** | **314 s (5,2 min)** – měření výšky 13 × 13–34 s a výzvy |
| **strojní čas celkem** | **751 s = 12,5 min** |

**Strojní čas typické iterace (≈ 54,5 s):**

| krok | s | poznámka |
|---|---|---|
| vyrovnání tlaku (V-F) | 1,0 | přejezd ventilu |
| nasátí vzduchu 7,6–8,2 ml | 10,8 | ventil 1 s + 4× rychlost |
| klid + kontrola lahvičky | 3,1 | ventil 1 s + klid 2 s |
| předtlak 3 ml | 3,5 | 4× rychlost |
| **tlačení k pacientovi** | **22,9** | ventil 1 s + ≈ 21–22 s detekce, 1 ml / 4 s |
| odtlakování | 2,0 | 2 přejezdy ventilu |
| dávka roztoku 4,25 ml | 6,1 | 3× rychlost |
| ustálení | 5,0 | `SALINE_SETTLE_MS` |

- Tlačení k pacientovi je 42 % iterace a je dané rychlostí
  1 ml / 4 s (podmínka detekce).
- Fáze 1 je delší kvůli většímu objemu (10 ml → 4 ml) a jednomu doplnění
  vzduchu: tlačení 58 s + doplnění 16 s.
- **Bez měřicí pauzy** (`LEVEL_MEASURE_PAUSE 0`) a bez výzev by celý
  proces trval ≈ **12,5 min** plus příprava. Odhad z 26. 11. byl 13,5 min.
- Největší zbývající rezerva mimo tlačení je nasátí vzduchu (10,8 s).
  Lze ho zrychlit, nesouvisí s detekcí. Dávka roztoku a ustálení zaberou
  dohromady 11 s.

## 5. Vzduch, roztok, ředění

![roztok a residual](img_produkce/obr8_roztok_residual.png)

- **Vzduch na jedno vytlačení** (předtlak + tlačení): iterace
  7,6–8,3 ml, Fáze 1 16,1 ml. Je to jen informativní údaj, o zastavení
  vzduch nerozhoduje. Mírný nárůst během běhu (I1 7,6 → Z 8,3 ml) je
  v řádu rozlišení.
- **Roztok:** 12 dávek × 4,25 ml = 51 ml, ve stříkačce zbylo 9,0 ml. Sedí
  s logem i s `physio_vol` na displeji.
- **K pacientovi** (z výšek): Fáze 1 ≈ 6,0 ml + 12 × ≈ 4,25 ml ≈ **57 ml**.
  V lahvičce zůstalo 4,0 ml.
- **Skutečné ředění** podle změřených zbytků: 4,0 / 8,25 = **0,47–0,50**
  na iteraci (průměr 0,485). Displej počítá s 0,5.

  | | displej | ze změřených výšek |
  |---|---|---|
  | residual po F1 | 40 % | 40 % |
  | residual po Z | 0,0098 % | **0,0066 %** |

  Displej je tedy **konzervativní** (ukazuje o něco víc zbytku, než
  skutečně zůstalo).

## Závěr

- Produkční firmware zvládl **celou proceduru bez zásahu**: 13 tlačení,
  13× zastavení podílem, **7,98 ± 0,09 mm (3,98 ± 0,06 ml)**, žádné
  falešné ani pozdní zastavení. Proběhlo jedno plánované doplnění vzduchu
  ve Fázi 1.
- Detekce je robustní:
  - vůči ±10 % kolísání absolutního signálu mezi cykly,
  - vůči šumu zvýšenému až 3–10× (I6–I11),
  - vůči doplnění vzduchu uprostřed tlačení.
- Strojní čas je 12,5 min. S měřením výšky obsluhou to bylo 17,8 min.
- K dořešení (nebrání provozu):
  - příčina dvou úrovní absolutního signálu;
  - zvýšený šum od 14:11;
  - případné zrychlení nasátí vzduchu.
