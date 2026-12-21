# Test 16 – rychlá série, práh r = 0,47 (cíl 8,0 mm = 4 ml)

## Proč

Po přeměření obou lahviček (PSMA i Lutathera) platí `h = 2,0 + 1,5·V`.
Test 15 (r = 0,57) zastavil na 9,14 mm = 4,76 ml. **Cíl je zbytek 4,0 ml =
8,0 mm.** Práh podle testu 14 (0,50 → 8,0 mm) a testu 15 (posun +0,5 mm,
→ 0,44) leží v rozmezí 0,44–0,50 → test 16 s **r = 0,47** (výchozí ve sketchi).

## Co je jinak (zrychlení, jako produkce)

| | test 15 | test 16 |
|---|---|---|
| klid před tlačením | 5 s + 1,5 s | 2 s |
| předtlak 3 ml | 15 s + 3 s klid | ~4 s (4× rychleji), hned otevření |
| klid po otevření pacienta | 5 s | 1 s (dojezd ventilu) |
| po zastavení | 15 s pod tlakem + 30 s | hned odvzdušnění, 3 s |
| nasátí vzduchu | 2× rychleji | 4× rychleji |
| cykly | 8 | 5 (vše 10 ml) |

Tlačení k pacientovi zůstává 1 ml / 5 s (detekce je na to naladěná).
Strojový čas cyklu ≈ 1 min místo ≈ 2,5 min.

## Postup

1. Nahrát sketch, Serial Monitor 115200 Bd, log do souboru.
2. `m` – dotykový test (spodní → C1, horní → C3).
3. `t`, `i` (kontrola: `r=0.47`, `cykly=5`).
4. `g` – suché hodnoty, 5 cyklů po 10 ml.
5. Po zastavení poslat **výšku hladiny [mm]** (zbytek objemu se kvůli
   smáčení stěn měří špatně).
6. Hladina pod 7 mm → další cykly nespouštět (`x`).
