# Analogie mimo radiofarmakoterapii a open-source / akademické projekty podobné našemu zařízení

> Rozsah: systémy z jiných oborů se stejnými principy (vytlačování kapaliny z lahvičky plynem,
> iterativní výplach/ředění nádoby, bezkontaktní kapacitní snímání hladiny malých nádob)
> a open-source / akademické projekty (stříkačkové a infuzní pumpy, automatizace radiofarmacie
> a laboratoří). Stav k 21. 12. 2026.
>
> **Metodická poznámka:** v tomto cloudovém sezení nebyly dostupné (DNS blokováno) domény
> `ti.com`, `pubmed.ncbi.nlm.nih.gov`, `patents.google.com`, `www.tecan.com`. Plné texty TI
> aplikačních poznámek (SNOA925/927/958), patentů a stránek Tecan proto nebyly přečteny –
> údaje níže pocházejí z výsledků vyhledávání (úryvky) a jsou tak označeny. Před citací v
> dokumentaci je vhodné ověřit v originálu.

## 1. Open-source stříkačkové / infuzní pumpy a automatizace radiofarmacie – existuje něco podobného?

### Takeaway
Open-source stříkačkových pump (Arduino/RPi + krokový motor + trapézová tyč) je řada a
hardwarově jsou velmi blízko naší pumpě, ale **žádná nalezená neřeší vyprazdňování lahvičky
vzduchem, ředicí cykly ani detekci hladiny**. Open-source radiosyntezátor ani open-source
dávkovač/aplikátor radiofarmak pro pacienta nalezen nebyl; existují jen jednotlivé
„low-cost" dávkovače (I-131) a komerční systémy.

### Cited Findings
- **Open-Source Syringe Pump Library** (Wijnen, Hunt, Anzalone, Pearce; PLoS ONE 9(9): e107216, 2014): 3D tištěná pumpa (RepRap), řízení Raspberry Pi s webovým rozhraním v Pythonu, cena ≈ 5 % a méně oproti komerční pumpě podobných parametrů; škálovatelný objem i motor; autoři uvádějí jako použití i „carefully controlled dosing of reagents, pharmaceuticals" — [PLOS ONE](https://www.plosone.org/article/info%3Adoi%2F10.1371%2Fjournal.pone.0107216); [Digital Commons MTU](https://digitalcommons.mtu.edu/materials_fp/15); [OpenBehavior](https://edspace.american.edu/openbehavior/project/syringe-pump/)
- **Poseidon** (Pachter Lab, Caltech; Booeshaghi et al., Scientific Reports 2019, DOI 10.1038/s41598-019-48815-9): stříkačkové pumpy s krokovým motorem → trapézová tyč → saně na lineárních ložiscích (push/pull), firmware pro Arduino, GUI, CAD; licence BSD-2; celý systém (3 pumpy + mikroskop) < 400 USD a < 1 h montáže; design vychází z knihovny Pearce Lab. Článek je hlavně o **zásadách návrhu open-source přístrojů** (dokumentace, modularita) — [Poseidon about](https://pachterlab.github.io/poseidon/about); [PMC6711986](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC6711986/); [GitHub fork OKH-Forks/poseidon](https://github.com/OKH-Forks/poseidon)
- HardwareX – single syringe pump (2021): 3D tištěné tělo, Arduino Leonardo + driver Pololu A4988 + NEMA 17, cca 113 USD, GPLv3 — [DOAJ HardwareX 2021](https://doaj.org/article/06f4bf5aeec34c979d768c80acc50a80); [PMC9121357](https://pmc.ncbi.nlm.nih.gov/articles/PMC9121357)
- HardwareX – push-pull pumpa pro kontinuální průtok (2022): Arduino Nano, NEMA 17 v mikrokrokování přes A4988 — [PMC (pmid 35492061)](https://pmc.ncbi.nlm.nih.gov/articles/pmid/35492061)
- HardwareX – OMIS (2018): 3D tištěná pumpa, Arduino, nízkopříkonový stepper (napájení z baterie/USB) — [DOAJ HardwareX 2018](https://doaj.org/article/973f1c0735c2425c9e1bdcafa7164e15)
- Další repozitář: OpenPump (gniezen) — [GitHub gniezen/openpump](https://github.com/gniezen/openpump)
- Pod názvem „OpenSyringePump" nebyl samostatný projekt nalezen (výsledky hledání odkazovaly na Poseidon a Pearce Lab) — [Poseidon about](https://pachterlab.github.io/poseidon/about)
- **Low-cost dávkovač kapalného I-131** (Institut Kanser Negara, Malajsie, AIP Conf. Proc. 1704, 2016): olověně stíněný dávkovač z recyklovaných dílů, cíl snížit náklady, údržbu a dávku personálu; zda je open-source, nebylo zjištěno — [AIP](https://pubs.aip.org/aip/acp/article/1704/1/030002/589986/A-simple-low-cost-of-liquid-I-131-dispenser-for); [OSTI](https://www.osti.gov/biblio/22494526)
- Starší „An automated radiopharmaceutical dispenser" (článek na ResearchGate, obsah nebyl ověřen) — [ResearchGate](https://www.researchgate.net/publication/14100972_An_automated_radiopharmaceutical_dispenser)
- Open-source laboratorní dávkovací roboty (ne radiofarmaka): **Sidekick** – 3D tištěný dávkovací robot za 710 USD — [PMC9168727](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC9168727/); **BioSamplr** – automatický odběr vzorků z bioreaktoru — [PMC9041172](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC9041172/)
- Bariéra komercializace open-source zdravotnické HW: samotný UL certifikát 5 000 až > 25 000 USD na produkt — [arXiv 2210.08976](https://arxiv.org/pdf/2210.08976)
- Hledání „open-source radiosynthesizer Arduino/Raspberry Pi HardwareX" nevrátilo žádný relevantní projekt (jen nesouvisející „radionics", mikrofluidika s RPi, OpenFlexure) — [PMC10605846 (Open Hardware for Microfluidics, RPi)](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10605846/)

### Inferences
- Naše mechanika (NEMA 17 + DRV8825 1/16 + trapézová tyč 8 mm + saně) je standardní open-source
  vzor; poučení z literatury jsou spíš **procesní**: Poseidon zdůrazňuje dokumentaci, BOM,
  modularitu a reprodukovatelnost montáže – pro náš projekt by se vyplatil podobný „kit"
  (BOM, CAD studny, montážní postup, kalibrační postup úhlů ventilů).
- Jedinečnost našeho zařízení není v pumpě, ale v kombinaci **vzduchové vytlačování + ředicí
  cykly + kapacitní stop na hladině** – v open-source světě analogii nemá.
- Open-source pumpy typicky nemají endstopy ani snímání okluze stejně jako my; okluzní
  detekce v nich nebyla nalezena (viz kap. 2 a 5 – průmysl ji řeší tlakem).

### Gaps
- Nenalezen žádný open-source radiosyntezátor ani open-source aplikátor terapeutických
  radiofarmak pro pacienta (hledáno GitHub/HardwareX/PLOS; nelze vyloučit práce mimo indexy).
- Obsah článku „An automated radiopharmaceutical dispenser" (ResearchGate 14100972) a
  polo-automatického FDG dávkovače s videem nebyl ověřen (fetch blokován).

## 2. Vytlačování kapaliny tlakem plynu v radiochemických syntézních modulech – jak poznají prázdnou lahvičku?

### Takeaway
Kazetové syntezátory (FASTlab, ELIXYS, Trasis, Synthra) přesouvají kapaliny **tlakem inertního
plynu (N2/He), vakuem nebo stříkačkovými pohony** – to je přímá analogie našeho vzduchového
pohonu. Konec přesunu se v nalezených zdrojích nehlídá kapacitně, ale **tlakovými senzory**
(tlak v cestě/reakční nádobce, testy těsnosti) a **radiodetektory** u ventilů / v cestě;
v patentech je i obecná metoda „integrál tlaku při otevřeném ventilu vs. práh = nádoba prázdná".

### Cited Findings
- Kazetové systémy přenášejí materiál kladným tlakem plynu, vakuem nebo stříkačkovými pohony (patent „Cassette for radiopharmaceutical synthesis", US20140213757A1) — [Google Patents US20140213757A1](https://patents.google.com/patent/US20140213757A1/en); [uspto.report](https://uspto.report/patent/app/20140213757) *(jen úryvek z vyhledávání)*
- Patent GE na diagnostický simulátor kazety FASTlab: syntezátor řídí přívod hnacího plynu (např. dusík) a vakua do kazety; simulátor obsahuje prvky, které snímají **tlak v průtokové cestě nebo v reakční lahvičce**; v lahvičce eluentu je senzor, který pozná nasazení lahvičky na propichovací kanylu (případně sílu) — [Google Patents US20140229152A1](https://patents.google.com/patent/US20140229152A1/en); [USPTO 10402508](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10402508) *(úryvek)*
- Patent kazety s **radiodetektorem na rovinné stěně** umístěným tak, aby detekoval aktivitu v jediné poloze kohoutu (stopcock) — [uspto.report 20140213757](https://uspto.report/patent/app/20140213757) *(úryvek; přiřazení k FASTlab nepotvrzeno)*
- Jiný formulační přístroj (US 7586102, „Automated system for formulating radiopharmaceuticals"): radiační detektory sledují purifikaci, **tlakové senzory sledují tok dusíku a identifikují netěsnosti** — [USPTO 7586102](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7586102) *(úryvek)*
- Obecný patent „Condition determining" (US 8727336, ne radiochemie): tlakový senzor zaznamenává tlak při otevřeném ventilu, **integrál se porovná s prahem a rozhodne, zda je nádoba prázdná** — [USPTO 8727336](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8727336) *(úryvek)*
- Kazetová syntéza [68Ga]Ga-DOTATOC: kohouty směrují tlak na VAC senzor pro **testy těsnosti a integrity filtru** — [MDPI Pharmaceuticals 18(9):1274](https://www.mdpi.com/1424-8247/18/9/1274)
- ELIXYS (UCLA): robot pro plyn a reagencie propíchne septum lahvičky **jednou jehlou pro inertní plyn a druhou pro tok reagencie** a přivádí vakuum a inertní plyn do portů kazety — [PubMed 23849185](https://pubmed.ncbi.nlm.nih.gov/23849185/); [eScholarship UCLA](https://escholarship.org/content/qt2p67d1nd/qt2p67d1nd.pdf) *(úryvek)*
- Automatizovaná syntéza 177Lu-DOTATATE: kazeta se na konci **dvakrát propláchne 0,9% NaCl** k odstranění zbytkové aktivity z cest — [PMC4937639](https://pmc.ncbi.nlm.nih.gov/articles/PMC4937639/)

### Inferences
- **ELIXYS = přesně náš princip na úrovni lahvičky**: dvě jehly septem, plyn jednou dovnitř,
  kapalina druhou ven. Rozdíl: syntezátory obvykle tlačí „do vyprázdnění" a konec poznají
  tlakem (prudký pokles odporu, když za kapalinou projde plyn) nebo radiodetektorem;
  my naopak **musíme zastavit dřív (4 ml zbytek)**, a proto potřebujeme hladinový snímač –
  tlakový „konec přesunu" nám nestačí, ale je cenný jako **pojistka** (ucpání, netěsnost).
- Plánované tlakové pojistky v CLAUDE.md (ucpání, přetlak, netěsnost, vyrovnání) odpovídají
  tomu, co syntezátory dělají standardně (testy těsnosti, integrita filtru, sledování tlaku
  v cestě). Metoda „integrál tlaku vs. práh" (US 8727336) je jednoduchá šablona pro detekci
  „lahvička je už prázdná / vzduch prošel k pacientovi" jako záložní kontrola.
- Radiodetektor u pacientské hadičky (jako u kazet „u kohoutu") by mohl být nezávislou
  kontrolou průchodu aktivity – stojí za zvážení až po tlakovém senzoru.

### Gaps
- Výrobní dokumentace GE FASTlab, Trasis AllinOne a Synthra s konkrétními senzory „prázdné
  lahvičky" nenalezena (patenty jen v úryvcích; plné texty nedostupné – blokován
  patents.google.com/pubmed).
- Není potvrzeno, které z patentovaných prvků (radiodetektor u kohoutu, tlakový senzor
  v cestě) jsou skutečně v komerčních FASTlab kazetách.

## 3. Kompoundingové roboty (cytostatika), uzavřené přenosové systémy a výplach lahviček – jak poznají prázdnou lahvičku?

### Takeaway
Roboty pro přípravu cytostatik (APOTECAchemo, KIRO Oncology) a „gravimetrické" workflow
ověřují dávku i zbytek v lahvičce **vážením (gravimetrie)**, ne snímáním hladiny. Výplach
salinou je v radiofarmacii standard: u dávkovačů (Intego) i v patentu infuzního systému
(zpětný výplach dutiny i dávkovací nádoby salinou), a klinické protokoly 177Lu vyžadují
proplach ≥ 10 ml a měření zbytkové aktivity.

### Cited Findings
- **APOTECAchemo**: lahvičky identifikuje foto-rozpoznáním a výškou a **váží uvnitř robota**; dávky připravuje s **gravimetrickou kontrolou kvality**; váha se kalibruje interně i externě denně; robot umí lahvičky opakovaně a bezpečně znovu použít (ověřeno media-fill simulacemi) — [Leiden Univ. Scholarly Publications](https://scholarlypublications.universiteitleiden.nl/access/item%3A4198893/view)
- **KIRO Oncology (Grifols)**: gravimetrické ověření ve všech fázích přípravy, čtečky čárových kódů a kamery; **BD Cato** (integrace s KIRO v Radboudumc) – „remnant management" pro bezpečné použití jedné lahvičky pro více příprav, gravimetrický modul s „hard stops" — [BD Cato Pharmacy](https://www.bd.com/en-eu/offerings/integrated-solutions/cato-software-solutions/bd-cato-pharmacy)
- Gravimetrický asistovaný workflow (TAWF) i robotika dosahují podobné přesnosti přípravy — [PMC7665334](https://pmc.ncbi.nlm.nih.gov/articles/PMC7665334) *(úryvek z vyhledávání; přiřazení výroku ke konkrétnímu PMC článku je z vyhledávače)*
- Systematický přehled technologií pro přípravu chemoterapie: častou chybou je nepoužití částečné (zbytkové) lahvičky; technologické řešení = automatická výzva — [PMC9494253](https://pmc.ncbi.nlm.nih.gov/articles/PMC9494253) *(úryvek)*
- **Bayer MEDRAD Intego** (PET infuzní systém, FDA 510(k) K080297, K100798): těsně před infuzí změří **dávku FDG i objem salinového proplachu v integrovaném dávkovém kalibrátoru**; přesnost ±2 % měřené dávky; dodaná dávka v ±10 % předepsané; rozsah 37–925 MBq; volitelná testovací injekce saliny 5–30 ml, dodatečný proplach 0–30 ml, průtok 0,5 nebo 1 ml/s; 510(k) obecně uvádí, že zařízení může mít detekci poruchy „air in, or blockage of, the infusion line" s alarmem — [FDA K080297](https://www.accessdata.fda.gov/cdrh_docs/pdf8/k080297.pdf); [FDA K100798](https://www.accessdata.fda.gov/cdrh_docs/pdf10/K100798.pdf); [Bayer AU – Intego](https://radiology.bayer.com.au/products/medrad-intego); [Bayer brožura 2022](https://radiology.bayer.com.au/sites/g/files/vrxlpx49276/files/2023-12/anz_pp-m-int-aus-0139-1_bayer_medrad_intego_brochure_2022.pdf)
- Validace Intego pro více radionuklidů (vč. 177Lu): **zbytková aktivita v hadičce 0,20 MBq ≈ 0,07 % průměrně dodané aktivity** — [PMC10861413](https://pmc.ncbi.nlm.nih.gov/articles/PMC10861413/)
- Patent Jubilant Draximage US 12,226,607 (2025, „Radiopharmaceutical delivery system and use thereof for patient infusion"): **zpětný výplach salinou „rinse" dutiny** od zbývajícího radiofarmaka a následné **natlačení saliny do nádoby s dávkou** k vytěžení zbytku — [Justia Patents 12226607](https://patents.justia.com/patent/12226607)
- Protokoly 177Lu-PSMA: po aplikaci proplach **≥ 10 ml fyziologického roztoku**, podaná aktivita se zaznamená měřením zbytkové aktivity lahvičky/stříkačky před a po; u 177Lu-PNT2002 se měří stříkačka, jehla a hadičky — [ClinicalTrials NCT04720157 protokol](https://cdn.clinicaltrials.gov/large-docs/57/NCT04720157/Prot_000.pdf); [NCT06322576 protokol](https://cdn.clinicaltrials.gov/large-docs/76/NCT06322576/Prot_SAP_000.pdf)

### Inferences
- Průmysl hlídá „kolik zbylo" **vážením nebo měřením aktivity**, ne hladinou. Pro nás je
  analogická levná pojistka **měření zbytkové aktivity lahvičky v dávkovém kalibrátoru po
  aplikaci** (jak vyžadují protokoly) – to je i nezávislé ověření, že ředicí schéma
  (11 × ředění na 4 ml, teoretický zbytek ≈ 0,5^11 násobku) skutečně funguje.
- Gravimetrie (tenzometr pod studnou / pod lahvičkou) je principiálně možná alternativa
  nebo křížová kontrola kapacitní hladiny – ale lahvička je propíchnutá jehlami a hadičky
  nesou síly, takže by se musela ověřit mechanická izolace (žádný zdroj pro naši
  geometrii nenalezen).
- Náš iterativní výplach (11 cyklů × 4,25 ml) je výrazně důkladnější než jednorázový
  proplach 10 ml hadičky v protokolech, ale **proplach hadičky za lahvičkou** po posledním
  vytlačení stojí za porovnání (u nás hadička 0,31 ml zůstává naplněná posledním ředěním).

### Gaps
- Nebyla nalezena data o zbytkovém objemu v lahvičce po robotickém odběru (APOTECA/KIRO),
  ani jak gravimetrie převádí zbytek na objem.
- Konkrétní mechanismus detekce vzduchu v Intego (ultrazvuk/optika) nenalezen.

## 4. Kapacitní / bezkontaktní snímání hladiny malých nádob (FDC1004, poměrová metoda, prstencové elektrody, LLD v pipetovacích robotech)

### Takeaway
Naše metoda (dva prstence, podíl přírůstků nad suchou hodnotou `L3/L1`) je blízká
**poměrovým (ratiometrickým) metodám** z TI aplikačních poznámek a z patentů na hladinoměry
nádrží (podíl `(C_U − C_U,prázdná)/(C_L − C_L,prázdná)`). TI dále doporučuje **„out-of-phase"
(OoP)** techniku s 180° posunutým stíněním proti vlivu blízkosti ruky. Pipetovací roboty
používají kapacitní LLD (cLLD, citlivé na vodivost, pěnu a okolí) a tlakovou LLD (pLLD),
často **obojí kombinovaně** – to je přímá obdoba plánu kapacita + tlak.

### Cited Findings
- **TI SNOA927** („FDC1004: Basics of Capacitive Sensing and Applications"): obecný úvod – blízkost/gesta, analýza materiálu, hladina (uspořádání „parallel fingers"); kapacitní snímání nahrazuje optické a mechanické metody — [TI SNOA927](https://ti.com/lit/pdf/SNOA927) *(úryvek z vyhledávání; PDF nedostupné)*
- **TI SNOA925** („Capacitive Sensing: Out-of-Phase Liquid Level Technique"): OoP technika s FDC1004 – stínění buzené **o 180° mimo fázi**, diferenciální režim, cílem je mj. **eliminace rušení blízkostí (ruka)**; referenční elektroda kapaliny (RL) musí být pod minimální hladinou, aby měření nezáviselo na kapalině a teplotě („the liquid level has to be higher than the RL height") — [TI SNOA925](https://ti.com/lit/pdf/SNOA925) *(úryvek)*
- **Datasheet FDC1004/-Q1**: ratiometrická metoda se třemi elektrodami – Level, Reference Liquid (RL, kompenzuje permitivitu a její změny), Reference Environment (RE, kompenzuje okolí); vstupy C_RE, C_RL, C_Lev, C_Lev(0) (prázdná nádoba), h_REF; „the ratio between the capacitance of the level and the reference electrodes allows simple calculation of the liquid level" (přesný vzorec je v datasheetu jako obrázek) — [TI FDC1004-Q1 datasheet (SNOSCZ4A)](https://ti.com/document-viewer/lit/html/SNOSCZ4A/GUID-0AC28429-9D1C-4AA9-8C74-C4804F083BBF); [TI FDC1004 datasheet](https://www.ti.com/document-viewer/FDC1004/datasheet/GUID-7A735E67-0699-46B0-9A2B-13A830E39F00)
- **TI SNOA958** – kalibrace pro měření hladiny s FDC1004 — [TI SNOA958](https://ti.com/lit/pdf/snoa958) *(jen název z vyhledávání)*; TI referenční návrh TIDU736 (hladina) — [TI TIDU736](https://ti.com/lit/tidu736)
- Patent „Measuring a liquid level in a tank with two measurement capacitors and two reference capacitors" (US 8181516): poměr **R = (C_U − C_U,empty)/(C_L − C_L,empty)** se koreluje s hladinou (text v úryvku zkomolený); jiný patent používá rozdílový tvar lev1 = K1 × (C_ref1 − C_ref2) — [USPTO 8181516](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8181516); [USPTO 9701128](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9701128) *(úryvky)*
- Patent EP2270445A1 „Self-compensating capacitive liquid level detector" — [Google Patents EP2270445](https://patents.google.com/patent/EP2270445) *(jen název)*
- Neinvazivní hladinoměr US4749988A: **dva vodivé pásy (band electrodes) vně nádoby**, rovnoběžně a těsně u sebe, čtené kapacitním detektorem — [Google Patents US4749988](https://patents.google.com/patent/US4749988) *(úryvek)*
- Patent na kapacitní detekci plnění v laboratorním vybavení: dvojice elektrod na zadní straně pro bezkontaktní měření — [USPTO 8763454](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8763454) *(úryvek)*
- Fringing-field senzory jsou vhodné pro bezkontaktní detekci hladiny, vztah hladina–kapacita téměř lineární — [All About Circuits](https://www.allaboutcircuits.com/industry-articles/how-to-design-capacitive-sensor-for-liquid-level-measurements/)
- **Pipetovací roboty – cLLD**: měří změnu kapacity mezi vodivou špičkou a uzemněnou deskou, práh spustí detekci; vyžaduje vodivé špičky a vodivé kapaliny (sérum, DNA, pufr „very good", destilovaná voda a ethanol „bad"); není spolehlivá pro neiontové kapaliny — [Hamilton FAQ LLD](https://www.hamiltoncompany.com/knowledge-base/faq/what-is-liquid-level-detection-lld-and-why-is-it-so-important); [Tecan knowledge portal – cLLD](https://www.tecan.com/knowledge-portal/how-does-clld-work-and-what-are-the-changes-with-introducing-a-new-multisense-airfca); [Tecan – detection modes Freedom EVO](https://www.tecan.com/knowledge-portal/liquid-detection-modes-in-freedom-evo)
- **pLLD**: tlakový senzor ve vzduchovém prostoru špičky zachytí změnu tlaku při dotyku hladiny; funguje i u nevodivých kapalin, je pomalejší než cLLD a lépe odolává falešné detekci od bublin a pěny — [Hamilton FAQ LLD](https://www.hamiltoncompany.com/knowledge-base/faq/what-is-liquid-level-detection-lld-and-why-is-it-so-important); [Tecan blog – LLD „sixth sense"](https://www.tecan.com/blog/liquid-level-detection-why-your-pump-needs-a-sixth-sense)
- Hamilton Microlab STAR má „dual LLD"; Tecan Cavro Omni Robot kombinuje cLLD a pLLD na jedné platformě — [Hamilton FAQ](https://www.hamiltoncompany.com/knowledge-base/faq/what-is-liquid-level-detection-lld-and-why-is-it-so-important); [Technology Networks – Cavro Omni](https://www.technologynetworks.com/genomics/product-news/advanced-liquid-level-detection-with-tecans-cavro-omni-robot-214725)
- Patent pipetovacího zařízení s integrovanou detekcí hladiny a/nebo plynových bublin — [USPTO 7479391](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7479391) *(úryvek)*

### Inferences
- Náš podíl `L3/L1` po odečtení suchých hodnot je strukturně stejný jako patentový
  `(C_U − C_U,empty)/(C_L − C_L,empty)` a jako TI ratiometrie: dělení vykrátí zisk
  (permitivita, samolepka, náplň). Rozdíl: TI/patenty mají **RL elektrodu trvale ponořenou**
  jako referenci, kdežto u nás se odkrývá i spodní prstenec → proto u nás podíl není
  lineární v hladině a používáme ho jako **práh** (0,37), ne jako spojitý hladinoměr.
  To je legitimní adaptace pro malou lahvičku bez místa na třetí elektrodu.
- TI **RE elektroda** (referenční „prostředí", mimo kapalinu) odpovídá naší **suché hodnotě
  z kalibrace v prázdné studně**; rozdíl je, že RE se měří **průběžně**, naše suchá hodnota
  je jednorázová → drift (teplota, dotyk studny) se u nás nekompenzuje. Zvážit CIN2/CIN4
  jako průběžnou referenci prostředí (volný vstup FDC1004 je k dispozici).
- **OoP technika** míří přesně na náš problém „dotyk studny zvedá šum L1 až ±1 pF";
  stojí za prostudování SNOA925 v plném znění (TI neumožňuje přímo – nutné otevřít mimo
  toto sezení).
- Pipetovací roboty ukazují, že **kombinace kapacity a tlaku** je průmyslový standard
  pro spolehlivost (cLLD rychlá, pLLD odolná proti pěně/bublinám). Naše kapalina
  (fyziologický roztok + radiofarmakum) je vodivá → kapacitní metoda je v „very good"
  kategorii; pěna/bubliny při probublávání vzduchu jsou ale přesně slabina cLLD.

### Gaps
- Plný text SNOA925 (OoP vzorce, dosažená přesnost) a SNOA958 (kalibrační postup) nebyl
  přečten – ti.com blokován.
- Nenalezen recenzovaný článek (MDPI Sensors apod.) o kapacitním snímání hladiny
  v **lahvičkách o objemu jednotek ml s prstencovými elektrodami**; hledání vrátilo jen
  patenty a obecné články.

## 5. Gravitační infuze – monitory kapání a detektory prázdného vaku v nemocnicích

### Takeaway
Detekce prázdného infuzního vaku / kapací komůrky je v praxi převážně **optická** (počítání
kapek, emitor–detektor nad a pod hladinou v komůrce), novější patenty uvádějí ultrazvuk/RFID;
kapacitní snímání vaků se objevuje hlavně ve starších patentech. Open-source analogie:
**DripOMeter** (HardwareX 2022, Arduino Pro Mini) a **Dripito** (ETH, STM32).

### Cited Findings
- **DripOMeter** (Venkatesh, Alagundagi, Garg a kol., HardwareX 2022): optický detektor kapek (zdroj světla + detektor napříč kapací komůrkou + dělič napětí), Arduino Pro Mini, alarm při výrazné odchylce od nastavené rychlosti; licence CERN OHL v2 – Weakly; srovnává s komerčními Shift Labs Drip Assist (optický, FDA cleared, 99 % přesnost) a Evelabs DripO — [PMC9418544](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC9418544/); [DOAJ HardwareX 2022](https://doaj.org/article/4d6afd911bc146a7a5b29ea827935e03); [IISc eprints](https://eprints.iisc.ac.in/76581/1/had_12_2022.pdf)
- **Dripito** (ETH Zürich, bakalářská práce): klip na kapací komůrku, počítá kapky, odhaduje průtok a celkový objem; jedna AA baterie, vlastní PCB STM32G0 — [GitHub Gluflex/dripito](https://github.com/Gluflex/dripito); [ETH Research Collection](https://www.research-collection.ethz.ch/items/62db6140-33c8-46ba-acbc-4132ef33fbe8)
- Smith a kol. (HardwareX 2022): Arduino systém pro klinický výzkum, měří rychlost infuze **závěsnými váhami** (gravimetricky) — [DOAJ HardwareX Apr 2022](https://doaj.org/article/d8c6cb7055b24801adf70b80b3de1c8d)
- Optický senzor v kapací komůrce (US7327273B2): emitor/detektor nad a pod očekávanou hladinou, signalizuje pokles pod nastavený bod; při prázdném vaku komůrka vyschne a tok se zastaví — [Google Patents US7327273](https://patents.google.com/patent/US7327273) *(úryvek)*
- Detektor prázdné nádoby s čidlem kapek (US 4703314): po vyprázdnění vaku kapky ustanou; metoda je náchylná na chyby (hladina v komůrce, rozstřik, okolní světlo) — [USPTO 4703314](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4703314); [USPTO 4665391](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4665391) *(úryvky)*
- CareFusion US 12,415,033 B2 (2025): kapací komůrka se senzorem v přívodním konci (vysílá signál, přijímá odraz), varianty ultrazvuk a RFID, RFID varianta umí určit prázdnou komůrku — [USPTO Gazette US12415033](https://patentsgazette.uspto.gov/week37/OG/html/1538-3/US12415033-20250916.html); [USPTO 12415033](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/12415033)
- Kapacitní snímač hladiny pro i.v. a katetrové vaky (US5135485A) — [Google Patents US5135485A](https://patents.google.com/patent/US5135485A) *(jen metadata, mechanismus neověřen)*
- Volumetrické pumpy: nebezpečný stav nastává, když se vak vyprázdní a pumpa běží dál (US 4277226 – pumpa s detektorem prázdného zásobníku a okluze) — [USPTO 4277226](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4277226) *(úryvek)*
- Patent „Empty infusion supply container annunciator and detection method" (US 9662444) — [USPTO 9662444](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9662444) *(jen název)*

### Inferences
- Gravitační infuze, kterou naše zařízení imituje, v nemocnicích **hladinu ve zdroji neměří**
  – hlídá až tok (kapky) za ním. Naše kapacitní snímání hladiny přímo v lahvičce je tedy
  „o úroveň výš" než běžný drip monitor.
- Optický drip-counter by u nás mohl sloužit jako **nezávislý indikátor toku** k pacientovi
  (ucpání = kapky ustanou při běžícím tlačení), ale náš systém kapací komůrku nemá
  (hadička 1 mm). Ekvivalent u nás = tlakový senzor (plánován).
- Známé slabiny optiky (rozstřik, okolní světlo) jsou analogií našeho mechanického šumu –
  odpovídající obranou je filtrace v čase (u nás koš 12 vzorků + okno 8 košů).

### Gaps
- Nenalezen recenzovaný srovnávací článek přesnosti detektorů prázdného vaku.
- Mechanismus US5135485A (kapacitní snímač vaku) nebyl ověřen – plný text nedostupný.
