# Commercial and research systems for automated administration of radiopharmaceuticals (comparison with the air-pressurised vial pump)

> Method note (21. 12. 2026): The research used WebSearch only. WebFetch could not reach any of the sources because the session's network blocks these hosts: tech.snmjournals.org, ema.europa.eu, southernscientific.co.uk, researchgate.net. So the claims below come from search-result summaries of the cited pages and were not read verbatim from full text. Anything not confirmed is listed under "Gaps". The URLs point to the original pages, so the claims can be checked once those hosts are allowed.

## 1. Therapeutic RLT (Lu-177, Ra-223, I-131, Y-90, Ac-225): label methods and dedicated administration devices

### Takeaway
The label methods for Lutathera and Pluvicto, gravity and peristaltic, already run the drug **directly from the original vial with two needles**:
- a short venting/inlet needle sits in the headspace;
- a long needle reaches the bottom of the vial and leads to the patient.

In the gravity method, saline from a bag flows into the vial through the short needle and displaces the drug. The fluid entering the vial is saline, not air. Dedicated commercial "therapy" automats exist:
- Tema Sinergie ASTER (CE, peristaltic);
- Comecer IRIS with the MULTISTROKE software;
- Lemer Pax Posijet Therapy mode and Theranojet ARA.

Their documented principle is either a peristaltic pump or a fractionation/syringe pump. None of them is documented to push **air** into the vial and stop on a liquid-level measurement.

### Cited Findings

**Label methods (Lutathera, Pluvicto) – the basis that our device imitates**
- The Pluvicto EU SmPC allows three methods: syringe injection, gravity infusion and peristaltic pump infusion. The gravity and peristaltic methods infuse "directly from its original container". After a dose reduction, the SmPC prefers the syringe or peristaltic method; the gravity dose must be adjusted beforehand — [EMA Pluvicto EPAR PI](https://www.ema.europa.eu/documents/product-information/pluvicto-epar-product-information_en.pdf)
- The Novartis US dosing guide lists the following methods: syringe ± syringe pump, gravity ± infusion pump, and peristaltic infusion pump — [Novartis Pluvicto HCP Administration Guide](https://www.cdn.fuse.novartis.com/FA-11494603_PLUVICTO%20HCP_Administration_Guide_%28Digital%29_9.25/FA-11494603.PDF); [Dartmouth Pluvicto dosing guide 2025](https://geiselmed.dartmouth.edu/radiology/wp-content/uploads/sites/47/2026/01/Pluvicto-therapy-Dosing-guide-2025.pdf)
- The label also requires a catheter flush with ≥ 10 ml of 0.9% NaCl before administration, and an activity check in a dose calibrator before and after administration. This includes the residual activity — [EMA Pluvicto EPAR PI](https://www.ema.europa.eu/documents/product-information/pluvicto-epar-product-information_en.pdf)
- The Novartis RLT Institute gives the vial + peristaltic pump method: the short needle must not be connected to the patient or the pump, and the long needle stays at the bottom of the vial for the whole infusion — [Novartis RLT Institute – administration methods](https://rltinstitute.novartis.com/providing-and-administering-rlt/administering-rlt/administration-methods)
- Pluvicto: the short venting needle is 2.5 cm, 20 G, with a **filter**. Lutathera: the short venting needle reduces the resistance of the pressurised vial. The long needle is 9 cm, 18 G and is fixed at the bottom of the vial — [Novartis RLT Institute](https://rltinstitute.novartis.com/providing-and-administering-rlt/administering-rlt/administration-methods); [Guideline Central – Pluvicto](https://www.guidelinecentral.com/drug/fb973a8d-7fea-4a7a-963f-2a8e67a46e55/)
- Lutathera, gravity method (US label):
  - a short 2.5 cm 20 G needle is connected to a 500 ml 0.9% NaCl bag;
  - a long 9 cm 18 G needle sits on the bottom of the vial and leads to the patient through a catheter pre-filled with saline;
  - saline flows into the vial by gravity, with the flow regulated by a clamp;
  - saline must not flow into the vial before the infusion starts;
  - no bolus.

  Protocol flow rates are 50–100 ml/h for 5–10 min, then 200–300 ml/h for 25–30 min, 30–40 min in total — [Drugs.com monograph](https://www.drugs.com/monograph/lutetium-lu-177-dotatate.html); [Lutathera USPI (Scribd)](https://www.scribd.com/document/544724221/Lutathera-USPI-20200528); [Ausrad protocol](https://apps.ausrad.com/protocols/Protocols/Nuclear%20Medicine/Lutathera.pdf)
- During gravity infusion, the level in the Lutathera vial should stay constant: the vial is a "dynamic mixing reservoir" in which saline continuously dilutes the drug — [Novartis RLT Institute](https://rltinstitute.novartis.com/providing-and-administering-rlt/administering-rlt/administration-methods); [Pharmaceutics 18:889 (2026, Univ. Napoli)](https://iris.unina.it/retrieve/734240fe-1dcc-4e5a-9063-298daab68415/pharmaceutics-18-00889.pdf)
- A 2026 study of the gravity method found that stepwise increases in infusion rate significantly speed up vial clearance and reduce stagnation of the drug in the lines — [Pharmaceutics 18:889 (2026)](https://iris.unina.it/retrieve/734240fe-1dcc-4e5a-9063-298daab68415/pharmaceutics-18-00889.pdf)
- JNMT (2019, Lutathera, gravity): **loss of air pressure in the vial** occurred in 4 of 37 administrations; fixing the needles helped — [JNMT 2019 jnmt.118.221846](https://tech.snmjournals.org/content/early/2019/04/19/jnmt.118.221846.full.pdf)
- EAHP 2025 (Portuguese hospital pharmacy): the gravity method left too much residual activity. The site added a **three-way stopcock on the short needle**, through which a syringe can **push air into the system** to drive the flow. This reportedly reduced the residual activity, and the drug stayed in the original vial — [EAHP abstract PSQ53159 (PDF)](https://eahp.eu/wp-content/uploads/2025/03/PSQ53159.pdf); [EAHP abstract page](https://eahp.eu/?p=53159)

**Tema Sinergie ASTER (therapy, Lu-177)**
- An automated stand for lutetium therapy, **CE marked** (LabLogic article, 2025). It uses a **peristaltic pump** for dosing and flow control, has a 30 mm lead-glass vial pot and a single-use transfer set, and the infusion can be stopped at any time. It also has a needle-stick safety lock and a glove-operable touch display — [LabLogic 2025 – ASTER for lutetium therapies](https://lablogic.com/news/2025/05/the-aster-an-automated-solution-for-lutetium-therapies); [LabLogic ASTER product page](https://lablogic.com/nuclear-medicine-and-pet/instruments/tema-sinergie/aster); [LabLogic 2024 news](https://lablogic.com/news/2024/02/automating-radiopharmaceutical-administration-with-the-tema-sinergie-aster)

**Comecer IRIS + MULTISTROKE (PET multidose injector extended to therapy)**
- IRIS is a class IIb, **CE marked** device: an automatic fractionator and injector. The mother vial goes in its shipping container, the activity is measured by a built-in ionisation chamber, and the device draws calibrated doses from a multi-dose or single-dose vial. It runs on a battery for 8 h. The older stated limit for the mother vial is 30 GBq (F-18 or equivalent) — [Comecer IRIS](https://www.comecer.com/iris-radiopharmaceutical-injector/); [Comecer IRIS multidose](https://comecer.com/iris-radiopharmaceutical-multidose-injector); [Comecer 3065 brochure](https://acc.making.com/wp-content/uploads/2024/09/Comecer_3065_brochure.pdf)
- With the latest software and the "MULTISTROKE" function, IRIS can inject therapeutic radiopharmaceuticals, mainly Lu-177 (Lutathera, Pluvicto) — [Comecer – high-volume 177Lu](https://lp.comecer.com/en/injection-of-high-volume-therapeutic-radiopharmaceuticals-with-177lu); [Comecer – diagnostic & therapeutic](https://lp.comecer.com/en/automatic-injections-for-diagnostic-and-therapeutic-radionuclides)
- IRCCS G. Pascale (Naples), the first hospital in Italy to inject Lu with IRIS. Before IRIS, RLT was given manually or "using home-made devices with significant doses to operators"; manual Lu-177 infusion gave up to 17 µSv/h — [Comecer reference – IRCCS Pascale](https://www.comecer.com/references/national-cancer-institute-irccs-g-pascale-foundation/)

**Lemer Pax – Posijet (Therapy mode) and Theranojet ARA**
- Posijet is a fractionation and injection unit, originally for PET. A "Therapy" mode was added for Lu-177-PSMA and Lu-177-DOTATATE; in 2023 it was described as "pending approval". The operator enters only the total administration time and the **rinse volumes**. The unit checks concentration and radionuclide, can partially administer single-dose vials, and produces an injection report — [Southern Scientific 2023](https://www.southernscientific.co.uk/news/2023/01/automating-the-administration-of-high-energy-radiopharmaceuticals-for-theranostics); [Southern Scientific – Posijet](https://www.southernscientific.co.uk/products-by-manufacturer/lemer-pax/posijet-r); [HTDS Posijet V4 brochure 2025 (FR)](https://www.htds.fr/wp-content/uploads/2025/07/Posijet-V4-1.pdf)
- Theranojet ARA is a shielded system for IV administration, mainly for Lu-177 and possibly alpha emitters:
  - vial shield of 21.5 mm lead glass + 7 mm Pb;
  - **two-channel pump** for progressive injection, described as designed to "avoid any risk of extravasation or the injection of air bubbles";
  - in use for Lutathera at AP-HP Beaujon (Paris) since summer 2023;
  - the datasheet says it "may not yet be licensed" in some countries.

  — [Southern Scientific – Theranojet ARA 2023](https://www.southernscientific.co.uk/news/2023/12/introducing-the-theranojet-r-ara-shielded-injection-system-for-theranostics); [Theranojet ARA datasheet](https://www.southernscientific.co.uk/data/file/6/d/Theranojet%C2%AEARA-Datasheet.1708092551.pdf); [product page](https://www.southernscientific.co.uk/products-by-manufacturer/lemer-pax/theranojet-r-rio)

**Academic and in-house systems for therapy**
- **InfuShield** (Nucl Med Commun 2017) is an in-house shielded enclosure for I-131, Y-90 and Lu-177. It uses **back-to-back syringes**, so the activity is moved hydraulically and a standard syringe pump sits outside the shield. The flow-rate deviation was at most 1.2% — [PMC5318158](https://pmc.ncbi.nlm.nih.gov/articles/PMC5318158/); [LWW](https://journals.lww.com/nuclearmedicinecomm/fulltext/2017/03000/infushield__a_shielded_enclosure_for_administering.11.aspx)
- **Jena** (Nuklearmedizin 2021): a lead box with a medical infusion pump. Radiation inside the box was fully shielded; staff exposure came only from the line outside the box and from the patient. Lu-177 PRRT/RLT was given with nearly complete delivery of the dose — [Nuklearmedizin 2021;60(02):164](https://thieme-connect.de/products/ejournals/html/10.1055/s-0041-1726721)
- **Single-puncture closed system** (JNMT 2026, prospective): a commercial closed vial spike (ChemoClave type) with a programmable infusion pump. Staff exposure fell by 85–91% compared with manual syringe administration — [JNMT 2026 jnmt.126.272098](https://tech.snmjournals.org/content/early/2026/08/04/jnmt.126.272098); SNMMI 2025 abstract [JNM 66 suppl 1 25137](https://jnm.snmjournals.org/content/66/supplement_1/25137)
- An older JNMT paper describes a "shielded, automated injector for energetic beta emitters", a modified commercial pump with a shield that largely eliminates exposure to bremsstrahlung radiation — [JNMT 23(1):29](https://tech.snmjournals.org/content/jnmt/23/1/29.full.pdf)
- Single-centre guidance for Lu-177-DOTATATE: an in-house 30 ml syringe shield (acrylic + Pb, graded-Z) with a shielded infusion pump — [JNMT 46(3):237](https://tech.snmjournals.org/content/46/3/237)
- The EANM/SNMMI/IAEA guide for setting up a theranostics centre recommends automatic dispensing and semi- or fully automated infusion pumps to reduce staff exposure — [EJNMMI 2022, s00259-022-05785-x](https://link.springer.com/article/10.1007/s00259-022-05785-x)
- WashU (JACMP 2023, Lu-177-PSMA programme): infusion directly from the vial at a rate set by the infusion pump, usually within 30 min — [Zoberi et al., JACMP 2023](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10113704/)

**Y-90 microspheres (SIRT): a vial flushed with liquid**
- The **TheraSphere** administration set (Boston Scientific) is single use. It includes:
  - an inlet and an outlet line;
  - a needle-plunger assembly that pierces the vial septum;
  - a 20 ml syringe and an empty vial for overflow;
  - one-way valves.

  The syringe draws flushing solution and pushes it through the vial, which carries the spheres out of the vial to the catheter. The set is primed manually to remove air. The dose vial sits in a 12 mm acrylic shield — [FDA H980006 (TheraSphere)](https://www.accessdata.fda.gov/cdrh_docs/pdf/H980006B.pdf); [Boston Scientific TheraSphere IFU](https://www.bostonscientific.com/content/dam/elabeling/pi/OTT-00221_Rev1_TheraSphere_en_s.pdf)
- According to the NRC, spheres settle in the outlet tubing below the recommended **20 ml/min** — [NRC ML23159A037](https://www.nrc.gov/docs/ML2315/ML23159A037.pdf)
- A Pennsylvania event (10/2024): after the first 10 ml flush, the liquid went into the overflow vial and the dosimeter reading did not fall, which pointed to an obstruction. Administration was stopped. Detection relied on **monitoring the activity in the vial** — [PA RPAC NMED events 9/2024–2/2025](https://files.dep.state.pa.us/RadiationProtection/BureauOfRadiationProtection/BRPPortalFiles/RPAC-2025/RPAC_NMED_EVENTS_9_2024_-_2_2025.pdf)
- **SIR-Spheres / SIROS** (Sirtex):
  - a reusable shielding dome and a disposable delivery set with a needleless D-Vial;
  - the D-line syringe gives the suspension in about 2 ml aliquots at about 5 ml/min, each followed by 2 ml of contrast from the B-line;
  - the older generation used a V-Vial with a 21 G needle and a holder.

  — [SIROS spec sheet](https://www.sirtex.com/media/4jtfdgqp/siros-spec-sheet-apm-us-034-07-20-v2.pdf); [SIROS delivery TD booklet](https://sirtex.com/media/jaopllgf/sd-td-001-rev-00-siros-delivery-system-td-booklet.pdf); [GUDID V-Vial Holder](https://accessgudid.nlm.nih.gov/devices/00850014612078)
- A local protocol (UW Madison): flushing "always with sterile water, NOT saline". This is a site rule, not the manufacturer's — [UW Radiology Y-90 SIR-Spheres 2017](https://radiology.wisc.edu/wp-content/uploads/2017/12/Y-90_SIRSpheres_with_Attachments_March_2017.pdf)

### Inferences
- **Our principle sits closest to the label gravity method.** Like it, our device uses the original vial with two needles, the long one to the bottom. The difference is that we push **air** into the headspace instead of saline, using a stepper-driven syringe. As a result, the liquid in the vial is **not** continuously mixed with saline; we dilute in discrete steps instead (4 ml residual + 4.25 ml saline, 11 iterations). The gravity method is the continuous version of the same idea, and our process is a "batch" (sequential) variant of it.
- The EAHP 2025 report (manual air push into the short needle through a three-way stopcock) and the JNMT 2019 observation (loss of air pressure in the vial) show that **air pressurisation of the vial** is used in practice, but only as a manual add-on. I found no commercial device built on it.
- TheraSphere is the closest analogue among commercial sets in terms of "pushing a medium through the original vial and flushing". However, it pushes liquid, not air, it is manual (syringe in the operator's hand), and it uses activity monitoring rather than a liquid-level sensor.
- None of the documented commercial therapy automats (ASTER, IRIS-MULTISTROKE, Posijet Therapy, Theranojet) mentions **non-contact capacitive level detection**. Where a principle is stated, it is a peristaltic pump or fractionation into a syringe or line.

### Gaps
- I could not confirm the exact pumping principle of Posijet, IRIS/MULTISTROKE or Theranojet (peristaltic or syringe). The manufacturer pages were not reachable through WebFetch, and the search summaries do not say.
- Regulatory status: ASTER and IRIS are CE marked, per the manufacturer and distributor. Posijet Therapy was "pending approval" in 2023, and I found no current status. I found no FDA 510(k) for ASTER, IRIS, Posijet or Theranojet.
- Prices: I found none for any of the systems.
- Ra-223 (Xofigo) and Ac-225: the search found no dedicated administration device. Xofigo is given as a slow IV injection with a syringe (not verified in this research).
- I-131: I found only patents and student projects for automated dispensing of capsules and liquid ([US7343724](https://patents.google.com/patent/US7343724), [US5309959](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/5309959)), and no commercial administration automat.
- I could not get the full text of the comparison "Lu-Dotatate administration using an infusion pump or a peristaltic pump" ([ResearchGate](https://www.researchgate.net/publication/363531797_Lu-Dotatate_administration_using_an_infusion_pump_or_a_peristaltic_pump_comparison_of_two_methods)), so its authors, journal and numbers are not in these notes.
- Trasis, Elysia-Raytest, MedXpertise, Kiro, ec2 Software, Theragenics, "LuMIN": the search found only synthesis modules (e.g. Elysia GAIA/LUNA for Lu-PSMA-I&T, [EJNMMI Radiopharm Chem 2026](https://link.springer.com/article/10.1186/s41181-026-00455-x)) or nothing. I found no administration device from these companies. Kiro (Kiro Grifols) makes compounding robots for oncology/PET, not RLT administration (not verified in this research).

## 2. PET/SPECT automatic dispensing and injection systems (pumping principles)

### Takeaway
PET injectors (MEDRAD Intego, Comecer IRIS, Tema Sinergie Karl100, Lemer Pax Posijet) draw from a **multi-dose vial** and measure the dose in a built-in ionisation chamber. They then flush the line with saline. Intego has an air detector and is FDA 510(k) cleared for F-18 FDG/NaF. They work with small volumes and high activities; none of them pressurises the vial with air and stops on a level reading.

### Cited Findings
- **MEDRAD Intego (Bayer):**
  - FDA 510(k) **K080297** (17. 6. 2008) and **K100798** (23. 6. 2010, the system + Source and Patient Administration Sets);
  - a mobile shielded cart for automated delivery of 18F-FDG or 18F-NaF.

  — [FDA K080297](https://www.accessdata.fda.gov/cdrh_docs/pdf8/k080297.pdf); [FDA K100798](https://www.accessdata.fda.gov/cdrh_docs/pdf10/K100798.pdf); [Innolitics K100798](https://510k.innolitics.com/device/K100798)
- Intego components: a radiopharmaceutical pump, a saline pump, a dose calibrator, an **air detector** and full shielding. Before infusion, the RP dose and the saline-flush volume are measured in the dose calibrator; the dose is then infused with a saline flush through a patient administration set — [JNMT CE 2024 (Delivery methods)](https://tech.snmjournals.org/content/jnmt/early/2024/11/12/jnmt.124.268043.full.pdf); [FDA K080297](https://www.accessdata.fda.gov/cdrh_docs/pdf8/k080297.pdf)
- The Intego manual names the indication as 18F-FDG / 18F-NaF only. I found nothing on Lu-177 — [Medrad Intego Operation Manual (manualslib)](https://www.manualslib.com/manual/1262211/Medrad-Intego.html)
- A Class 2 recall of Intego Source Administration Sets (Z-0627-2016, 30. 11. 2015): sets more than one year past manufacture did not pass the pressure test during occlusion — [FDA recall 142291](https://www.accessdata.fda.gov/scripts/cdrh/cfdocs/cfRES/res.cfm?id=142291)
- **Tema Sinergie Karl100:**
  - automatic dispensing and injection for PET/SPECT;
  - each single-use syringe is automatically connected to the main set in an isolated vented box with a filtered, controlled atmosphere (Class A);
  - the dose from the multi-dose vial passes through an in-line 0.22 µm filter;
  - Lu-177 appears in the compatibility list.

  — [Karl100 brochure (LabLogic)](https://lablogic.com/data/file/6/f/Karl%20100%20Brochure.1624273151.pdf); [LabLogic Karl100](https://lablogic.com/nuclear-medicine-and-pet/instruments/tema-sinergie/karl-100)
- **Comecer IRIS:** the mother vial goes in its transport container; the whole activity is measured by an ionisation chamber in the fractionation system; calibrated doses are injected; dosing by weight comes in from the workflow software. CE class IIb — [Comecer IRIS](https://www.comecer.com/iris-radiopharmaceutical-injector/); [Comecer 3065 brochure](https://acc.making.com/wp-content/uploads/2024/09/Comecer_3065_brochure.pdf)
- A review of delivery methods (JNMT 53(1), 2025) compares global strategies (manual, automatic dispensing, injectors) for reducing staff exposure — [JNMT 53(1):2](https://tech.snmjournals.org/content/53/1/2)
- A study on introducing automatic PET dispensing and injection showed lower extremity and whole-body doses for staff — [ResearchGate 42541379](https://www.researchgate.net/publication/42541379_The_introduction_of_automated_dispensing_and_injection_during_PET_procedures_a_step_in_the_optimisation_of_extremity_doses_and_whole-body_doses_of_nuclear_medicine_staff)
- The FDA product-code category for infusion pumps (FRN) allows a piston, roller or peristaltic pump; this is generic, not specific to Intego — [FDA K100798 record](https://www.accessdata.fda.gov/scripts/cdrh/cfdocs/cfPMN/pmn.cfm?ID=K100798)
- Compounding peristaltic pumps (Baxa Repeater, Ipax ProntoPump K200893) are examples of the peristaltic principle for transfer from a vial — [Innolitics K200893](https://fda.innolitics.com/device/K200893)

### Inferences
- PET injectors solve a different problem from ours: precise fractionation of small volumes from a multi-dose source. They need an ionisation chamber and syringe/peristaltic dosing. Their "end of dose" is defined by activity or volume, not by the level in the vial.
- An air-in-line detector (Intego, the Theranojet claim) is the standard safety element on the patient line. Our device has no such detector on the patient line; a sudden L1 jump/drop only partly covers this. This is a possible inspiration (non-contact ultrasound air-in-line sensor on the tubing). This is a design inference, not a sourced fact.

### Gaps
- I did not verify the exact pump type of Intego (piston/syringe vs peristaltic), IRIS and Karl100 from full text.
- Prices: none found.

## 3. Devices that pressurise the vial with gas/air and stop on a sensor

### Takeaway
I found **no** commercial or academic radiopharmaceutical administration device that drives the content out of the vial with air or gas pressure and stops on a sensor (level, air-in-line or activity). Air pressurisation of the vial appears only as a **manual** practice add-on (EAHP 2025) and as an unwanted state in the gravity method (JNMT 2019). Patents with gas pressurisation concern other uses.

### Cited Findings
- EAHP 2025: a three-way stopcock on the short needle with a syringe that pushes air into the vial to drive the flow, which reduced the residual activity — [EAHP PSQ53159](https://eahp.eu/wp-content/uploads/2025/03/PSQ53159.pdf)
- JNMT 2019: loss of air pressure in the vial during the Lutathera gravity method (4/37) — [JNMT 2019](https://tech.snmjournals.org/content/early/2019/04/19/jnmt.118.221846.full.pdf)
- US4192438: a device that displaces radioactive **xenon gas** from a sealed vial using an inert gas under pressure. It is for a gas, not liquid administration — [Google Patents US4192438](https://patents.google.com/patent/US4192438)
- US9139316 / US10226401 "Closed vial fill system for aseptic dispensing":
  - the pump draws product from a bulk vial;
  - pressurised gas only **pressurises the filled vial afterwards**, so it is not used to expel the liquid;
  - an optional CAV sensor measures concentration, activity and volume.

  — [US9139316](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9139316); [US20120222774](https://uspto.report/patent/app/20120222774)
- Bayer patents US9056164 ("Radiopharmaceutical administration methods, fluid delivery systems…") and IN2014DN11061A ("Radiopharmaceutical delivery and tube management system") cover radiopharmaceutical delivery. The search summaries say nothing about vial pressurisation or a level sensor — [US9056164](https://patents.google.com/patent/US9056164); [IN2014DN11061A](https://patents.google.com/patent/IN2014DN11061A/en)
- Non-contact level sensing in vials exists as a separate patent field (US8467981, US9140597), for vaccine and other vials, not for radiopharmaceuticals — [US8467981](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8467981); [US9140597](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9140597)

### Inferences
- Combining the following looks **unique** within what this research found:
  - air pressurisation from a stepper-driven syringe;
  - the original septum vial;
  - non-contact capacitive level detection in a well (FDC1004, ring electrodes);
  - servo three-way stopcocks.

  Before any patent or publication step, a professional patent search (Espacenet, full text of the Bayer, Comecer and Lemer Pax families) is still needed; this research was limited to search summaries.
- An advantage of air over saline drive (to be verified): the drug in the vial is not diluted continuously, so the volume and dilution of each step are defined. A drawback: the gas is compressible, and the vial pressure and leak tightness cannot be monitored without a pressure sensor. The JNMT 2019 observation of pressure loss supports the need for a pressure sensor, which our project already plans.

### Gaps
- I did not read the full patent claims, especially the Bayer family US9056164 and any Comecer or Lemer Pax patents. Patents on "vial pressurization radiopharmaceutical infusion" from Asian applicants (CN/KR) were not searched.

## 4. Iterative dilution / rinsing of the vial with saline to minimise residual activity

### Takeaway
No device uses **discrete iterative dilution** (empty to a residual → add saline → repeat) the way we do. Related approaches exist:
- **continuous** dilution in the gravity method;
- **rinse volumes** in Posijet Therapy;
- a **back-flush** with a syringe pump;
- saline flushing in SIRT.

Reported residuals are about 1.5% for an IV pump (Lutathera) and up to about 13% in a cassette system without a flush.

### Cited Findings
- Gravity method: the vial acts as a dynamic mixing reservoir in which saline continuously dilutes the drug; faster infusion speeds up emptying — [Pharmaceutics 18:889 (2026)](https://iris.unina.it/retrieve/734240fe-1dcc-4e5a-9063-298daab68415/pharmaceutics-18-00889.pdf)
- Lutathera with an IV pump instead of gravity: 25 infusions, mean vial activity 200.7 mCi, mean residual 3.02 mCi, **1.5 ± 0.7%** after decay correction — [JNM 60 suppl 1:2076](https://jnm.snmjournals.org/content/60/supplement_1/2076)
- Pluvicto with a syringe pump:
  - long tubing with a straight flush left about 1.03 mCi;
  - short tubing with a straight flush left about 1.19 mCi;
  - short tubing with a straight flush plus a **back-flush** left **0.16 mCi**, a residual reduction of 84–86%.

  — [JNM 64 suppl 1:TS14](https://jnm.snmjournals.org/content/64/supplement_1/TS14)
- A volumetric pump study: the residual in the vial was 124.3 ± 16.9 MBq (method 1) vs 80.9 ± 19.3 MBq (method 2) — [EJHP 2022 ejhpharm-2022-003489](https://ejhp.bmj.com/content/early/2022/09/13/ejhpharm-2022-003489)
- Posijet Therapy mode: the operator enters **rinse volumes** and the total time — [Southern Scientific 2023](https://www.southernscientific.co.uk/news/2023/01/automating-the-administration-of-high-energy-radiopharmaceuticals-for-theranostics)
- A cassette system (2017, labelling comparison): about 12.6–13.8% residual in the delivery vial for several radionuclides, including Lu-177, with no stated flush — [PMC5612754 tab1](https://pmc.ncbi.nlm.nih.gov/articles/PMC5612754/table/tab1)
- Y-90-DOTATOC: retention in the vial 0.26 ± 0.12%, in the tubing 0.34 ± 0.08% — [JNM 58 suppl 1:907](https://jnm.snmjournals.org/content/58/supplement_1/907)
- Lu-177-PSMA through a TIVAP port: residual in the port components < 2% (phantom) — [arXiv 2601.20549](https://www.arxiv.org/pdf/2601.20549)

### Inferences
- Our scheme, a 4 ml residual diluted ×≈0.5 per step over 11 iterations, gives a theoretical residual of about 4 ml × 0.485^11 / fill ≈ 0.01–0.05% of the original activity. This is our own calculation from CLAUDE.md, not a source. In theory that is an order of magnitude below the reported 1.5% (IV pump) and comparable to the best back-flush. Measuring the real residual in a dose calibrator would be a strong argument for a publication.
- The label requires a residual measurement in a dose calibrator after administration. Our device would have to support this in the workflow: removing the vial and line after `HOTOVO` (done).

### Gaps
- I found no study with discrete iterative vial dilution for Lu-177. Not finding it does not prove it does not exist (search only, no full text).
- The full text of the infusion vs peristaltic pump comparison for Lu-DOTATATE was not available.

## 5. Regulatory status and prices (summary)

### Takeaway
Confirmed: MEDRAD Intego has FDA 510(k) K080297/K100798 (F-18 only), Comecer IRIS is CE IIb, and Tema Sinergie ASTER is CE (per the distributor). Posijet Therapy was "pending approval" in 2023. Theranojet ARA is in clinical use in France, but its datasheet carries a licensing caveat. I found no prices.

### Cited Findings
- Intego K080297 (2008), K100798 (2010) — [FDA K080297](https://www.accessdata.fda.gov/cdrh_docs/pdf8/k080297.pdf); [FDA K100798](https://www.accessdata.fda.gov/cdrh_docs/pdf10/K100798.pdf)
- IRIS class IIb CE — [Comecer IRIS](https://www.comecer.com/iris-radiopharmaceutical-injector/)
- ASTER CE — [LabLogic 2025](https://lablogic.com/news/2025/05/the-aster-an-automated-solution-for-lutetium-therapies)
- Posijet Therapy "pending approval" (2023) — [Southern Scientific 2023](https://www.southernscientific.co.uk/news/2023/01/automating-the-administration-of-high-energy-radiopharmaceuticals-for-theranostics)
- Theranojet ARA "may not yet be licensed/available in your country" — [Theranojet ARA datasheet](https://www.southernscientific.co.uk/data/file/6/d/Theranojet%C2%AEARA-Datasheet.1708092551.pdf)
- TheraSphere is an FDA device approved through HDE/PMA (H980006, P200029) — [FDA H980006](https://www.accessdata.fda.gov/cdrh_docs/pdf/H980006B.pdf); [FDA P200029 S011](https://www.accessdata.fda.gov/cdrh_docs/pdf20/P200029S011C.pdf); SIR-Spheres PMA P990065 — [FDA P990065 S014](https://www.accessdata.fda.gov/cdrh_docs/pdf/P990065S014D.pdf)

### Inferences
- A device of our kind would most likely fall under infusion pumps, EU MDR class IIb (it actively administers a drug). This analogy is based on IRIS being class IIb and is not verified in MDR rules.

### Gaps
- Prices: none found for any system (they are not public; a distributor quote would be needed).
- I did not verify whether Intego, Karl100 or Posijet are still in production in 2026, or whether any have been discontinued.
