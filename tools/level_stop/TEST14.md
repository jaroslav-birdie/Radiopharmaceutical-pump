# Test 14 – široké rozmítnutí prahu podílu (hledání kolena)

## Proč

Test 13b (`r` = 0,45 / 0,40 / 0,35 / 0,31 / 0,28, 5 cyklů) zastavil **vždy
přesně na 7 mm** (horní hrana spodního prstence) – bez ohledu na `r`.
Přitom skutečný poměr `L3/L1` při zastavení přesně sledoval nastavený
práh (naměřeno 0,276 až 0,430, těsně pod každým z pěti prahů) – detekce
tedy funguje přesně podle zadání, jen celý tenhle rozsah leží v jednom
**strmém „kolenu"** křivky poměr↔výška, které `r` v tomhle pásmu vůbec
nerozliší.

Vysoká reprodukovatelnost (±0 mm na 5 bězích s různým `r`) je dobrá
zpráva. Zastavení ale nastává moc nízko – chceme ho posunout do **mezery
mezi prstenci**, asi o 1,5 mm výš (cíl ~8,5 mm).

## Co sketch dělá jinak než test 13b

- **`TPL_TABLE`** rozšířena na 9 hodnot, široce nahoru:
  `0,75 / 0,68 / 0,62 / 0,56 / 0,50 / 0,45 / 0,38 / 0,30 / 0,20`.
  `cycleCount` výchozí 9 (= velikost tabulky).
- Statický žebříček **se neopakuje** – z testu 13b víme, že absolutní `L`
  během tlačení (pod tlakem) vychází ~7× vyšší než statický (bez tlaku),
  takže statická křivka pro volbu `r` stejně neplatí.
- **Dotykový test (`m`) se opakuje**, i když minule vyšel správně –
  mapování kanálů se mezi předchozími běhy opakovaně lišilo (viz
  `CLAUDE.md`), takže jedno potvrzení samo o sobě nestačí.

## Postup

1. Nahrát `tools/level_stop/level_stop.ino`, Serial Monitor **115200 Bd**,
   log zapisovat do souboru.
2. `m` – prst na **spodní** prstenec musí přebít **C1**, na **horní**
   **C3** (C2 nepřipojeno). Jinak `n<spodní><svislá><horní>` (výchozí
   `n123`) a `m` zopakovat.
3. `t` (vzduchová stříkačka plná), `i` (kontrola).
4. `g` – 9 cyklů, pokaždé 10 ml, práh podle tabulky výše. Po každém
   zastavení a 30 s klidu **znovu vyjmout penicilinku a změřit výšku
   hladiny** od vnějšího dna, poslat číslo.
5. Pokud hladina klesne pod 6 mm, další cykly nespouštět (`x`).
6. Log poslat jako soubor.

## Co z toho bude

Devět dvojic (`r`, naměřená výška) – má ukázat, kde přesně leží koleno
křivky (jestli vůbec v tomhle rozsahu je) a jestli existuje `r`, které
dá zastavení v mezeře mezi prstenci (~8,5 mm) místo na hraně spodního
prstence (7 mm).
