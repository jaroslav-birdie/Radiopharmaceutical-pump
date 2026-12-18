# Analýza testu 14 (18. 12. 2026, 14:40–15:16)

Log `CIN1_18122026` – 9 cyklů po 10 ml, práh podílu `L3/L1 ≤ r` podle tabulky.

## Mapa kanálů

Dotykový test `m`: prst nejdřív přebil C1 (CIN1), pak C3 (CIN3) → spodní =
CIN1, horní = CIN3 (`n123`), shodně s opravou po testu 13.
Suché hodnoty C1 1,689 / C3 1,746 pF.

## Výsledky

| cyklus | r | L3/L1 při stopu | výška [mm] | pozn. |
|---|---|---|---|---|
| 1 | 0,75 | 0,746 | 10,0 | jedna jehla nebyla zcela zasunuta (v provozu nebude) |
| 2 | 0,68 | 0,664 | 9,8 | |
| 3 | 0,62 | 0,594 | 9,0 | |
| 4 | 0,56 | 0,558 | 8,5 | |
| 5 | 0,50 | 0,482 | 8,0 | |
| 6 | 0,45 | 0,442 | 7,5 | stop po doplnění vzduchu |
| 7 | 0,38 | 0,369 | 7,0 | stop po doplnění vzduchu |
| 8 | 0,30 | 0,292 | 6,5 | stop po doplnění vzduchu |
| 9 | 0,20 | (0,218) | 4,5 | zastavila záloha **vrchol** L1 − L3, práh nedosažen |

- Výška roste s `r` **plynule a monotónně**, žádné „koleno“: proložení
  cyklů 2–8 `h = 3,77 + 8,57 · r` mm, rozptyl kolem přímky 0,14 mm
  (výšky odečítané po 0,5 mm). Závěr testu 13b („vždy 7 mm bez ohledu
  na r“) se nepotvrdil – r 0,45/0,38/0,30 dává 7,5/7,0/6,5 mm, tedy rozdíly
  srovnatelné s přesností odečtu.
- **Cíl 8,5–8,8 mm ⇒ r ≈ 0,55–0,59, doporučeno r = 0,57** (≈ 8,7 mm).
- Start (klid před tlačením) L3/L1 0,887–0,916 → rezerva proti falešnému
  zastavení 0,3. Žádné předčasné zastavení, kontrola shody vždy OK.
- Kontrola lahvičky dvakrát správně odmítla start bez lahvičky (L ≈ 0).
- L1 (spodní) zůstává na svém maximu až do ≈ 6,5 mm (L1/max 0,98–1,0),
  pak klesá – záloha vrchol L1 − L3 tak leží ≈ 4,5 mm (≈ 1,3 ml zbytku),
  jako poslední záchrana přijatelné.
- Každé `r` jen jednou – opakovatelnost pro zvolený práh zatím neznámá.

## Další krok

Test 15: pevný práh `q0.57`, 5 cyklů 10 ml + 3 cykly start iterace (~7 ml).
Inkoust se netestuje – mění smáčivost ošetřeného skla (film), v provozu nebude. Potom převod do produkce (mapa CIN1 spodní / CIN3 horní,
`LVL_STOP_Q_MAX 0,57`, šablona jen zápis).
