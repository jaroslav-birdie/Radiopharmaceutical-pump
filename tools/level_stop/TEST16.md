# Test 16 – rychlá série, výška + zbytek objemu

## Proč

Test 15 (r = 0,57) zastavil na 9,14 ± 0,14 mm. Obsluha ale naměřila zbytek
≈ 5,5 ml, tabulka výšek v CLAUDE.md dává pro 9,14 mm jen 4,4 ml. Cíl je
o 1,5 ml níž. Než se práh posune, je potřeba znát skutečný vztah
výška ↔ zbytek, proto se po každém zastavení zapisuje obojí.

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
3. `q<r>` – práh podle výsledku měření objemů (výchozí 0,57), `t`, `i`.
4. `g` – suché hodnoty, 5 cyklů po 10 ml.
5. Po zastavení poslat **výšku [mm] a zbytek [ml]**, např. `8.5 4.2`.
6. Hladina pod 6 mm → další cykly nespouštět (`x`).
