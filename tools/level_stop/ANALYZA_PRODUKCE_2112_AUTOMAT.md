# Analýza automatického produkčního běhu 21. 12. 2026, 14:35–14:47

Firmware `1886129`:

- `FLOW_S_PER_ML 4`;
- `STEP_MODE_DEFAULT 0` a `LEVEL_MEASURE_PAUSE 0`, tedy bez krokování
  a bez měření výšky;
- `SAMPLE_LOG 1`.

Plná 10ml lahvička, **Fáze 1 + 11 iterací + závěrečné vytlačení = 13 tlačení**.
Po vložení lahvičky proběhlo vše **bez jediného zásahu** až do `HOTOVO`.
Nebyla žádná chyba ani pauza.

- log: `logy/produkce_2112_1435_automat.txt`
- skript: `analyza/produkce_2112.py`
  (`python3 analyza/produkce_2112.py logy/produkce_2112_1435_automat.txt img_automat logy/produkce_2112_1402.txt`;
  třetí argument je srovnávací běh)
- grafy: `img_automat/`
- srovnání: `ANALYZA_PRODUKCE_2112.md` (běh 14:02 s měřením výšek)

Suché hodnoty: C1 1,690 / C3 1,745 pF. Ve 14:02 to bylo 1,689 / 1,745, takže
sestava je stabilní.

## 1. Bod zastavení

Výšky hladiny se tentokrát neměřily. Bod zastavení se proto posuzuje podle
podílu L3/L1 a porovnává se s během 14:02, kde výšky změřené jsou
(7,98 ± 0,09 mm).

![výsledky](img_automat/obr6_vysledky.png)

| | F1 | I1 | I2 | I3 | I4 | I5 | I6 | I7 | I8 | I9 | I10 | I11 | Z |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| L3/L1 klid (start) | 0,889 | **0,750** | 0,846 | 0,831 | 0,845 | 0,839 | 0,808 | 0,809 | 0,842 | 0,840 | 0,848 | 0,846 | 0,852 |
| L3/L1 při stopu | **0,350** | 0,367 | 0,353 | 0,359 | 0,355 | 0,358 | 0,354 | 0,365 | 0,352 | 0,356 | 0,362 | 0,363 | 0,367 |
| L3/max při stopu | 0,448 | 0,509 | 0,457 | 0,472 | 0,456 | 0,454 | 0,462 | 0,480 | 0,454 | 0,470 | 0,474 | 0,467 | 0,477 |
| L3/L1 posledního koše (0,6 s) | **0,271** | 0,306 | 0,294 | 0,292 | 0,299 | 0,306 | 0,302 | 0,311 | 0,292 | 0,300 | 0,314 | 0,315 | 0,323 |

- **Vždy zastavil podíl.** Šablona (rezerva L3/max 0,45–0,51 proti 0,40) ani
  žádná záloha nezasáhla.
- Podíl při stopu:

  | běh | L3/L1 při stopu |
  |---|---|
  | tento | 0,359 ± 0,006 |
  | 14:02 | 0,362 ± 0,004 |

  Rozdíl je v rámci zrnitosti okna (≈ 0,01 na koš). **Iterace I1–Z jsou
  tedy stejná populace jako běh 14:02**, kde vyšlo 7,98 ± 0,09 mm.
- **Výjimka je Fáze 1.** Zastavila se o něco níž: podíl 0,350, poslední koš
  0,271 proti obvyklým 0,29–0,32. Podrobně viz kap. 2.
- Na startu všech iterací byl podíl ≥ 0,75, tedy nad prahem 0,60.

## 2. Fáze 1 – doplnění vzduchu těsně před cílem

![Fáze 1](img_automat/obr9_faze1_doplneni.png)

Ve Fázi 1 dojde vzduch ve stříkačce po předtlaku 3 ml a dalších 7 ml tlačení.
Pacient se uzavře, stříkačka se doplní a tlačení pokračuje. Po znovuotevření
pacienta se 1,5 s neberou vzorky (`LVL_RESUME_SETTLE_MS`).

| | běh 14:02 | tento běh |
|---|---|---|
| podíl při uzavření (koš / okno) | 0,90 / 0,90 – hladina daleko nad prstenci | **0,35 / 0,42** – hladina už prakticky v cíli, okno 4,8 s ji ještě nedohnalo |
| po doplnění | dalších 26 s tlačení, běžné zastavení | zastavení 1,8 s po znovuotevření (3 koše), koš 0,29 → 0,27 |
| vzduch ve Fázi 1 | 16,1 ml | 10,4 ml |

Hladina tak skončila **o něco níž než obvykle**:

- poslední koš 0,27 proti 0,30 obvykle;
- podle sklonu z testu 14 (≈ 8,6 mm na jednotku podílu) je to odhadem
  **o 0,2–0,3 mm, tedy ≈ 0,15–0,2 ml níž**, zhruba 7,7–7,8 mm;
- stejné závěry podporuje I1: start s podílem 0,750 (obvykle 0,81–0,85),
  jen 4,2 ml vzduchu při tlačení (obvykle ≈ 5).

Mechanismus:

1. Okno 4,8 s se zpožďuje za skutečnou hladinou zhruba o 0,07 v podílu.
   Při běžném tlačení je to zahrnuté v prahu 0,37, který byl nastaven na
   změřené výšky.
2. Pacient se uzavřel ve chvíli, kdy skutečná hladina byla už v cíli, ale
   okno ještě ne.
3. Po znovuotevření teče kapalina zbytkovým přetlakem lahvičky. Detekce je
   1,5 s slepá a pak ještě potřebuje 3 koše, než okno klesne pod 0,37.

Hodnocení:

- Odchylka je malá a v bezpečném směru: hladina 7,7–7,8 mm je pořád uvnitř
  spodního prstence (5,5–8,5 mm), daleko nad hrotem jehly. Do zbytku se
  promítne jen u Fáze 1, ředění dalších iterací to neovlivní.
- Stejná situace může nastat v kterémkoli tlačení, kde dojde vzduch těsně
  před cílem. Ve Fázi 1 je to nejpravděpodobnější, protože objem k vytlačení
  (≈ 6 ml roztoku) je blízko obsahu stříkačky.
- **Možná úprava (zatím neprovedena):** hned po znovuotevření porovnat
  poslední koš s prahem odpovídajícím zpoždění okna (≈ 0,30) a případně
  zastavit hned na prvním koši. Tady by to ušetřilo ≈ 1,2 s toku.
  Případně zkrátit slepou dobu 1,5 s. Na zařízení 25. 11. se ale ukázal
  přechodový jev při otevření s předtlakem, takže zkrácení je potřeba
  ověřit na logu.

## 3. Průběh kapacit

![surové kapacity](img_automat/obr3_cykly_surove.png)

![detekce](img_automat/obr4_detekce_zarovnano.png)

- Tvar je stejný jako ve 14:02:
  - otevření pacienta = skok nahoru;
  - C3 má plató a posledních ≈ 12 s klesá lineárně;
  - podíl L3/L1 klesá z ≈ 0,84 na 0,37 a křivky iterací se kryjí.
- **Absolutní signál je tentokrát jednotný:** L1 při stopu 3,02–3,14 pF
  ve všech 13 cyklech. Dvě úrovně z běhu 14:02 (2,8 vs. 3,4 pF) se
  neopakovaly. Výjimkou je jen klid v I1 (L1 2,66 pF). Tam obě kapacity
  během předtlaku skokem spadnou o ≈ 0,7 pF na obvyklou úroveň, viz
  obr. 3, I1, ≈ 3 s.
  - Vypadá to na přechodný stav u stěny nebo jehly po dávce roztoku (kapka,
    film), který se při předtlaku srovná.
  - Ve 14:02 to nejspíš byly cykly s „vysokou úrovní“.
  - Na podíl a bod zastavení vliv nemá.
- Fáze 1: během doplnění stojí obě kapacity klidně (pacient uzavřen,
  lahvička pod tlakem).

![šablona](img_automat/obr5_sablona.png)

## 4. Šum

![šum](img_automat/obr7_sum.png)

| úsek | klid [pF] | tlačení [pF] |
|---|---|---|
| F1–I3 a I10–Z | 0,02–0,04 | 0,14–0,19 |
| I4–I9 (≈ 14:39:50 – 14:44:30) | 0,14–0,22 | 0,22–0,32 |

- Je to stejný jev jako ve 14:02: tam byl úsek I6–I11 dlouhý zhruba 5–7 min.
  Úsek začne v klidu, trvá několik minut a sám odezní, takže jde o vnější
  zdroj. Kandidáti: pohyb nebo osoba u studny, jiný přístroj, klimatizace.
  Doporučuji při dalším běhu zapsat čas a co se kolem dělo.
- **Na zastavení vliv nemá:** podíl při stopu v hlučném úseku je
  0,352–0,365, mimo něj 0,350–0,367.

## 5. Časy

![časová osa](img_automat/obr1_casova_osa.png)

![doba cyklů](img_automat/obr2_doba_cyklu.png)

| | čas |
|---|---|
| **celkem od zapnutí** | **738 s = 12 min 18 s** (14:35:33,6 → 14:47:51,8) |
| příprava | 23 s, z toho 19 s čekání na Enter (příprava, kalibrace, vložení lahvičky) |
| **od vložení lahvičky do HOTOVO** | **715 s = 11 min 55 s**, bez jakéhokoli zásahu |
| Fáze 1 | 70 s |
| I1 | 43 s (nasátí jen 0,4 ml, stříkačka byla po Fázi 1 téměř plná) |
| I2–I11 | 53,8–55,3 s |
| závěrečné vytlačení + naplnění stříkačky | 54,5 s |

Typická iterace (≈ 55 s), stejná jako ve 14:02:

| krok | s |
|---|---|
| vyrovnání | 1,0 |
| nasátí ≈ 8 ml | 10,9 |
| klid + kontrola | 3,1 |
| předtlak | 3,5 |
| **tlačení k pacientovi** | **23,5** (ventil 1 s + 22,5 s detekce) |
| odtlakování | 2,0 |
| roztok | 6,1 |
| ustálení | 5,0 |

- Proti běhu 14:02 (strojní čas 12,5 min + 5,2 min měření) je proces
  kratší o 5,7 min. Z toho 5,2 min je odpadlé měření a zbytek je kratší
  Fáze 1 (méně vzduchu, viz kap. 2).
- Tlačení k pacientovi zabírá 43 % iterace, mimo ně jsou nejdelší nasátí
  vzduchu (10,9 s) a dávka roztoku s ustálením (11,1 s).

## 6. Vzduch, roztok, aktivita

![roztok](img_automat/obr8_roztok_residual.png)

- **Vzduch na jedno vytlačení** (předtlak + tlačení):

  | | ml |
  |---|---|
  | Fáze 1 | 10,4 |
  | I1 | 7,2 |
  | ostatní | 7,9–8,2 |

  Konec Fáze 1 přišel brzy po doplnění.
- **Roztok:** 12 × 4,25 = 51 ml, ve stříkačce zbylo 9,0 ml. Vzduchová
  stříkačka se na konci naplnila 8,2 ml na plný objem.
- **Zbytek aktivity** (zbytek 4,0 ml, tedy ředění 0,485 na iteraci, jako
  ve 14:02): ≈ **0,0067 %**, při 7 400 MBq ≈ **0,50 MBq**. Fáze 1 skončila
  o ≈ 0,15–0,2 ml níž, takže skutečný zbytek bude ještě o ≈ 4–5 % menší.

## Závěr

- **Automatický běh funguje:** od vložení lahvičky 11 min 55 s bez zásahu,
  13× zastavení podílem a žádná falešná ani chybějící detekce.
- Iterace zastavují stejně jako v ověřeném běhu 14:02 (podíl
  0,359 ± 0,006 vs. 0,362 ± 0,004), takže výšky odpovídají **≈ 8,0 mm
  (4,0 ml)**.
- **Fáze 1** skončila odhadem o 0,2–0,3 mm níž. Příčina: doplnění vzduchu
  přišlo ve chvíli, kdy hladina už byla v cíli. Odchylka je v bezpečném
  směru.
- Volitelná úprava je zastavit hned po znovuotevření, pokud je poslední koš
  ≤ 0,30.
- Opakující se úsek se zvýšeným šumem (několik minut uprostřed běhu) má
  vnější příčinu a detekci neruší.
