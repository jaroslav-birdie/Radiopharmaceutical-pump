# Analýza kompletního produkčního běhu 21. 12. 2026 14:02–14:20
# (Fáze 1 + 11 iterací + závěrečné vytlačení, firmware 3f463b3).
# Použití: python3 produkce_2112.py <log> <adresar_obrazku> [<srovnavaci_log>] [<napln_ml>]
# Od Fáze 1a/1b (předstop) je v logu o cyklus víc: F1a se nepočítá mezi
# zastavení na kritické hladině. <napln_ml> přepíše náplň lahvičky z logu.
# Bez měření výšek obsluhou (automatický běh) se výšky neukazují; zbytek
# pro ředění se bere 4,0 ml a obr. 6 porovná podíly se srovnávacím logem.
import re
import sys
from datetime import datetime

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

LOG, OUT = sys.argv[1], sys.argv[2]
REF = sys.argv[3] if len(sys.argv) > 3 and sys.argv[3] != "-" else None
VIAL_ARG = float(sys.argv[4]) if len(sys.argv) > 4 else None
BIN, WIN = 12, 8            # LVL_BIN_SAMPLES, LVL_WIN_BINS
Q_STOP = 0.37

plt.rcParams.update({"figure.dpi": 110, "font.size": 9,
                     "axes.grid": True, "grid.alpha": 0.3})
C_LO, C_UP, C_Q = "#1f77b4", "#d62728", "#2ca02c"

line_re = re.compile(r"^(\d\d:\d\d:\d\d\.\d+) -> (.*)$")


def tsec(s):
    t = datetime.strptime(s, "%H:%M:%S.%f")
    return t.hour * 3600 + t.minute * 60 + t.second + t.microsecond / 1e6


samples = {}                 # cyklus -> list (t_ms, faze, vzduch, C1, C3, host_t)
events = []                  # (host_t, text)
for raw in open(LOG, encoding="utf-8", errors="replace"):
    m = line_re.match(raw.rstrip("\n"))
    if not m:
        continue
    t, body = tsec(m.group(1)), m.group(2)
    p = body.split(";")
    if len(p) == 7 and p[0].isdigit():
        samples.setdefault(int(p[0]), []).append(
            (int(p[1]), p[2], float(p[3]), float(p[4]), float(p[5 + 1]), t))
    else:
        events.append((t, body))

T0 = events[0][0]
dry = [float(x) for x in re.search(r"C1=([\d.]+) C3=([\d.]+)",
                                   next(b for _, b in events if "suche hodnoty" in b)).groups()]

# ---------- výšky, stop, klid ----------
heights = [float(b.split(":")[1].replace(",", ".")) for _, b in events if b.startswith("# obsluha:")]
stops = [tuple(float(x) for x in re.search(
    r"L1=([\d.]+) L3=([\d.]+) pF\s+L3/L1=([\d.]+)\s+L3/max=([\d.]+)\s+vzduch ve strikacce ([\d.]+)", b).groups())
    for _, b in events if "kapalina L1=" in b and "L3/max" in b]
rests = [tuple(float(x) for x in re.search(
    r"C1=([\d.]+) C3=([\d.]+) pF, kapalina L1=([\d.]+) L3=([\d.]+), L3/L1=([\d.]+)", b).groups())
    for _, b in events if "] Klid: C1=" in b]
N = len(stops)
PRE = any("PREDVYTLACENI" in b for _, b in events)    # Fáze 1a/1b
if PRE:
    labels = ["F1a", "F1b"] + [f"I{i}" for i in range(1, N - 2)] + ["Z"]
else:
    labels = ["F1"] + [f"I{i}" for i in range(1, N - 1)] + ["Z"]
K0 = 1 if PRE else 0         # první cyklus se zastavením na kritické hladině
m_v = [float(b.split()[3]) for _, b in events if b.startswith("# Napln lahvicky")]
VIAL = VIAL_ARG or (m_v[0] if m_v else 10.0)
HAVE_H = len(heights) == N - K0
if HAVE_H and PRE:
    heights = [float("nan")] + heights
vol = [(h - 2.0) / 1.5 for h in heights] if HAVE_H else [4.0] * N


def stop_info(path):
    """Podíl při stopu, L3/max a změřené výšky ze srovnávacího logu."""
    txt = open(path, encoding="utf-8", errors="replace").read()
    q = [float(x) for x in re.findall(r"L3/L1=([\d.]+)\s+L3/max", txt)]
    qm = [float(x) for x in re.findall(r"L3/max=([\d.]+)", txt)]
    h = [float(x.replace(",", ".")) for x in re.findall(r"# obsluha: ([\d,.]+)", txt)]
    return q, qm, h


# ---------- časová osa z textových událostí ----------
def find(pattern, start):
    for i in range(start, len(events)):
        if re.search(pattern, events[i][1]):
            return i
    return None


cyc_seg = []   # na cyklus: seznam (nazev, t0, t1)
idx = find(r"\[Faze 1a?\] ===== TLACENI", 0)
cycle_starts = [idx]
while True:
    j = find(r"===== VYROVNANI tlaku", cycle_starts[-1] + 1)
    if j is None:
        break
    cycle_starts.append(j)
end_idx = find(r"# HOTOVO", 0)
bounds = cycle_starts + [end_idx]

SEG_PAT = [  # (nazev, regex zacatku)
    ("vyrovnání", r"Vyrovnani tlaku \(V-F\)"),
    ("nasátí vzduchu", r"Nasati [\d.]+ ml vzduchu|DOPLNENI vzduch"),
    ("klid + kontrola", r"Klid \(vzduch S-V\)|Klid: kontrola|===== TLACENI: kontrola|===== TLACENI do"),
    ("předtlak 3 ml", r"Predtlak [\d.]+ ml \(pacient"),
    ("tlačení k pacientovi", r"Pacient OTEVREN, detekce"),
    ("odtlakování", r"KRITICKA HLADINA|PREDVYTLACENI hotovo"),
    ("měření obsluhou", r">>> ZMER vysku"),
    ("roztok 4,25 ml", r">>> \[Faze 1[ab]?\] Dalsi krok: PRIDANI|===== PRIDANI"),
    ("ustálení 5 s", r"Ustaleni po (pridani|roztoku)"),
    ("plnění stříkačky", r"Naplneni strikacky"),
]
SEG_COL = {
    "vyrovnání": "#9edae5", "nasátí vzduchu": "#aec7e8", "klid + kontrola": "#c7c7c7",
    "předtlak 3 ml": "#ffbb78", "tlačení k pacientovi": "#d62728", "doplnění vzduchu": "#ff9896",
    "odtlakování": "#c5b0d5", "měření obsluhou": "#f7d26b", "roztok 4,25 ml": "#98df8a",
    "ustálení 5 s": "#dbdb8d", "plnění stříkačky": "#aec7e8", "potvrzení obsluhou": "#f7d26b",
}
for c in range(len(bounds) - 1):
    a, b = bounds[c], bounds[c + 1]
    marks = []
    for k in range(a, b):
        txt = events[k][1]
        for name, pat in SEG_PAT:
            if re.search(pat, txt) and (not marks or marks[-1][0] != name):
                marks.append((name, events[k][0]))
                break
        if re.search(r"Strikacka prazdna|Vzduch dosel", txt):
            marks.append(("doplnění vzduchu", events[k][0]))
        if re.search(r"Pacient znovu OTEVREN", txt):
            marks.append(("tlačení k pacientovi", events[k][0]))
        if re.search(r"# obsluha:", txt):
            marks.append(("_po_mereni", events[k][0]))
        if re.search(r"# Pridani [\d.]+ ml roztoku|\] Pridani [\d.]+ ml roztoku", txt):
            marks.append(("roztok 4,25 ml", events[k][0]))
    # rozdělit čekání na obsluhu ve Fázi 1 (potvrzení přidání roztoku)
    segs = []
    end_t = events[b][0]
    for i, (name, t) in enumerate(marks):
        t1 = marks[i + 1][1] if i + 1 < len(marks) else end_t
        if name == "_po_mereni":
            name = "potvrzení obsluhou"
        if t1 - t > 0.05:
            segs.append((name, t, t1))
    # sloučit po sobě jdoucí stejné
    merged = []
    for s in segs:
        if merged and merged[-1][0] == s[0]:
            merged[-1] = (s[0], merged[-1][1], s[2])
        else:
            merged.append(s)
    cyc_seg.append(merged)

prep_end = events[cycle_starts[0]][0]
total = events[end_idx][0] - T0
operator = [t1 - t0 for segs in cyc_seg for n, t0, t1 in segs
            if n in ("měření obsluhou", "potvrzení obsluhou")]
prep_waits = []
for k, (t, b) in enumerate(events[:cycle_starts[0] + 1]):
    if b.startswith(">>>"):
        prep_waits.append(events[k + 1][0] - t)


def seg_sum(c, name):
    return sum(t1 - t0 for n, t0, t1 in cyc_seg[c] if n == name)


# ---------- vzorky: L, filtr detektoru ----------
def det_series(c):
    """Okno detektoru (průměr 8 košů po 12 vzorcích) přes vzorky p/w."""
    s = [x for x in samples[c] if x[1] in "pw"]
    t = np.array([x[0] for x in s]) / 1000.0
    l1 = np.array([x[3] for x in s]) - dry[0]
    l3 = np.array([x[4] for x in s]) - dry[1]
    # koše zarovnané na poslední vzorek (zastavení padá na konec koše;
    # takto přepočet sedí se zapsanými L1/L3 při stopu na ±0,005 pF)
    nb = len(s) // BIN
    o = len(s) - nb * BIN
    bt = t[o + BIN - 1::BIN]
    b1 = l1[o:].reshape(nb, BIN).mean(1)
    b3 = l3[o:].reshape(nb, BIN).mean(1)
    w1 = np.array([b1[max(0, i - WIN + 1):i + 1].mean() for i in range(nb)])
    w3 = np.array([b3[max(0, i - WIN + 1):i + 1].mean() for i in range(nb)])
    full = np.arange(nb) >= WIN - 1
    return t, l1, l3, bt, w1, w3, full


det = {c: det_series(c) for c in samples}
cycles = sorted(samples)
t_stop = {c: det[c][3][-1] for c in cycles}

# ========== obr1: časová osa celého běhu ==========
fig, ax = plt.subplots(figsize=(12, 5.2))
ax.barh(len(cycles), prep_end - T0, left=0, color="#e0e0e0", edgecolor="k", lw=0.3)
seen = set()
for i, segs in enumerate(cyc_seg):
    y = len(cycles) - 1 - i
    for n, t0, t1 in segs:
        ax.barh(y, t1 - t0, left=t0 - T0, color=SEG_COL.get(n, "#888"), edgecolor="k", lw=0.3,
                label=None if n in seen else n)
        seen.add(n)
ax.set_yticks(range(len(cycles) + 1))
ax.set_yticklabels(list(reversed(labels)) + ["příprava"])
ax.set_xlabel("čas od zapnutí [s]")
ax.set_title(f"Časová osa běhu 21. 12. 14:02:40 – 14:20:26 (celkem {total / 60:.1f} min)")
ax.legend(ncol=5, fontsize=7, loc="upper center", bbox_to_anchor=(0.5, -0.12))
fig.tight_layout()
fig.savefig(f"{OUT}/obr1_casova_osa.png")

# ========== obr2: doba cyklů – skládaný sloupcový graf ==========
order = ["vyrovnání", "nasátí vzduchu", "klid + kontrola", "předtlak 3 ml", "tlačení k pacientovi",
         "doplnění vzduchu", "odtlakování", "roztok 4,25 ml", "ustálení 5 s", "plnění stříkačky",
         "měření obsluhou", "potvrzení obsluhou"]
fig, ax = plt.subplots(figsize=(11, 4.6))
bottom = np.zeros(len(cycles))
for n in order:
    v = np.array([seg_sum(c, n) for c in range(len(cycles))])
    if v.sum() == 0:
        continue
    ax.bar(labels, v, bottom=bottom, color=SEG_COL[n], edgecolor="k", lw=0.3, label=n)
    bottom += v
mach = [sum(t1 - t0 for n, t0, t1 in cyc_seg[c] if n not in ("měření obsluhou", "potvrzení obsluhou"))
        for c in range(len(cycles))]
for i, (b, m_) in enumerate(zip(bottom, mach)):
    ax.text(i, b + 1, f"{b:.0f} s\n(stroj {m_:.0f})", ha="center", fontsize=7)
ax.set_ylabel("doba [s]")
ax.set_ylim(0, bottom.max() * 1.18)
ax.set_title("Doba jednotlivých cyklů (F1 = Fáze 1, I = iterace, Z = závěrečné vytlačení)")
ax.legend(ncol=4, fontsize=7, loc="upper right")
fig.tight_layout()
fig.savefig(f"{OUT}/obr2_doba_cyklu.png")

# ========== obr3: surové C1/C3 v každém cyklu (k, r, p, w) ==========
fig, axs = plt.subplots(4, 4, figsize=(14, 11), sharey=True)
for i, c in enumerate(cycles):
    ax = axs.flat[i]
    s = samples[c]
    stop_ms = det[c][0][-1] * 1000
    s = [x for x in s if x[0] <= stop_ms + 3000]
    t = np.array([x[0] for x in s]) / 1000
    ax.plot(t, [x[3] for x in s], color=C_LO, lw=0.6, label="C1 spodní")
    ax.plot(t, [x[4] for x in s], color=C_UP, lw=0.6, label="C3 horní")
    ph = [x[1] for x in s]
    for code, col in (("k", "#c7c7c7"), ("r", "#ffbb78")):
        ts = [x[0] / 1000 for x in s if x[1] == code]
        if ts:
            ax.axvspan(min(ts), max(ts), color=col, alpha=0.35, lw=0)
    e_mid = [x[0] / 1000 for x in s if x[1] == "e" and x[0] < stop_ms]
    if c == 1 and e_mid:
        refill = [x for x in e_mid if x > 10]
        ax.axvspan(min(refill), max(refill), color="#ff9896", alpha=0.35, lw=0)
    ax.axvline(stop_ms / 1000, color="k", ls="--", lw=0.8)
    ax.axhline(dry[0], color=C_LO, ls=":", lw=0.7)
    ax.axhline(dry[1], color=C_UP, ls=":", lw=0.7)
    ax.set_title(f"{labels[i]}: výška {heights[i]:.1f} mm" if HAVE_H else
                 f"{labels[i]}: stop L3/L1 = {stops[i][2]:.3f}", fontsize=9)
    if i % 4 == 0:
        ax.set_ylabel("C [pF]")
    if i >= 12:
        ax.set_xlabel("t od začátku klidu [s]")
for j in range(len(cycles), 16):
    axs.flat[j].axis("off")
axs.flat[0].legend(fontsize=7, loc="lower left")
axs.flat[15].text(0.02, 0.6, "šedě: klid (kontrola lahvičky)\noranžově: předtlak 3 ml\n"
                  "růžově: doplnění vzduchu (F1)\n--- zastavení\n··· suché hodnoty",
                  transform=axs.flat[15].transAxes, fontsize=9, va="top")
fig.suptitle("Surové kapacity C1 / C3 – každé tlačení (50 ms vzorky)", fontsize=11)
fig.tight_layout()
fig.savefig(f"{OUT}/obr3_cykly_surove.png")

# ========== obr4: okno detektoru zarovnané na zastavení ==========
cmap = plt.get_cmap("viridis")
fig, axs = plt.subplots(1, 3, figsize=(14, 4.4))
for i, c in enumerate(cycles):
    t, l1, l3, bt, w1, w3, full = det[c]
    # čas s otevřeným pacientem (pauza na doplnění vzduchu vypuštěna)
    x = (np.arange(len(bt)) - (len(bt) - 1)) * BIN * 0.05
    col = cmap(i / (len(cycles) - 1))
    axs[0].plot(x, w1, color=col, lw=1)
    axs[1].plot(x, w3, color=col, lw=1)
    axs[2].plot(x[full], (w3 / w1)[full], color=col, lw=1, label=labels[i])
axs[0].set_title("L1 = C1 − suchá (spodní), okno 4,8 s")
axs[1].set_title("L3 = C3 − suchá (horní), okno 4,8 s")
axs[2].set_title("podíl L3/L1 (rozhoduje o zastavení)")
axs[2].axhline(Q_STOP, color="k", ls="--", lw=0.8)
axs[2].text(0.02, Q_STOP + 0.02, "stop 0,37", fontsize=8, transform=axs[2].get_yaxis_transform())
for ax in axs:
    ax.set_xlabel("čas s otevřeným pacientem do zastavení [s]")
axs[0].set_ylabel("pF")
axs[2].legend(ncol=2, fontsize=6.5)
fig.suptitle("Průběh detekce ve všech 13 tlačeních (zarovnáno na okamžik zastavení)", fontsize=11)
fig.tight_layout()
fig.savefig(f"{OUT}/obr4_detekce_zarovnano.png")

# ========== obr5: šablona bez času ==========
fig, axs = plt.subplots(1, 2, figsize=(11, 4.4))
for i, c in enumerate(cycles):
    t, l1, l3, bt, w1, w3, full = det[c]
    col = cmap(i / (len(cycles) - 1))
    m3, m1 = w3[full].max(), w1[full].max()
    axs[0].plot(w3[full] / m3, w1[full] / m1, color=col, lw=1, label=labels[i])
    axs[1].plot(w3[full] / m3, (w3 / w1)[full], color=col, lw=1)
axs[0].set_xlabel("L3 / max L3  (postup hladiny →, zprava doleva)")
axs[0].set_ylabel("L1 / max L1")
axs[0].invert_xaxis()
axs[0].set_title("Tvar průběhu nezávisle na čase")
axs[1].set_xlabel("L3 / max L3")
axs[1].set_ylabel("L3/L1")
axs[1].invert_xaxis()
axs[1].axhline(Q_STOP, color="k", ls="--", lw=0.8)
axs[1].axvline(0.40, color="gray", ls=":", lw=0.8)
axs[1].text(0.41, 0.8, "šablona 0,40", fontsize=8, color="gray")
axs[1].set_title("Podíl proti postupu hladiny")
axs[0].legend(ncol=2, fontsize=6.5)
fig.tight_layout()
fig.savefig(f"{OUT}/obr5_sablona.png")

# ========== obr6: výsledky po cyklech ==========
fig, axs = plt.subplots(2, 2, figsize=(12, 7.5))
ax = axs[0, 0]
if HAVE_H:
    ax.plot(labels, heights, "o-", color="k")
    ax.axhline(8.0, color=C_Q, ls="--", lw=1)
    ax.axhspan(8.0 - 0.3, 8.0 + 0.3, color=C_Q, alpha=0.1)
    ax.set_ylim(7.0, 9.0)
    ax.set_ylabel("výška hladiny [mm]")
    ax2 = ax.twinx()
    ax2.set_ylim((7.0 - 2) / 1.5, (9.0 - 2) / 1.5)
    ax2.set_ylabel("zbytek [ml]")
    ax2.grid(False)
    ax.set_title(f"Výška po zastavení: {np.mean(heights):.2f} ± {np.std(heights, ddof=1):.2f} mm "
                 f"(cíl 8,0 mm = 4,0 ml)")
else:
    q_now = [s_[2] for s_ in stops[K0:]]
    ax.plot(labels[K0:], q_now, "o-", color=C_Q, label=f"tento běh {np.mean(q_now):.3f} ± {np.std(q_now, ddof=1):.3f}")
    if REF:
        rq, _, rh = stop_info(REF)
        ax.plot(labels[K0:K0 + len(rq)], rq, "s--", color="gray",
                label=f"běh 14:02 {np.mean(rq):.3f} ± {np.std(rq, ddof=1):.3f} "
                      f"(výšky {np.mean(rh):.2f} ± {np.std(rh, ddof=1):.2f} mm)")
    ax.axhline(Q_STOP, color="k", ls=":", lw=0.8)
    ax.set_ylim(0.33, 0.39)
    ax.set_ylabel("L3/L1 v okamžiku zastavení")
    ax.legend(fontsize=7, loc="lower right")
    ax.set_title("Bod zastavení (bez měření výšky) – srovnání s během 14:02"
                 + (" (F1a = předstop, mimo graf)" if PRE else ""))
ax = axs[0, 1]
ax.plot(labels, [s[2] for s in stops], "o-", color=C_Q, label="L3/L1 při stopu")
ax.plot(labels, [s[3] for s in stops], "s-", color="gray", label="L3/max při stopu")
ax.plot(labels, [r[4] for r in rests], "^-", color="#9467bd", label="L3/L1 v klidu (start)")
ax.axhline(Q_STOP, color=C_Q, ls="--", lw=0.8)
ax.axhline(0.40, color="gray", ls=":", lw=0.8)
ax.axhline(0.60, color="#9467bd", ls=":", lw=0.8)
ax.set_ylim(0.3, 1.0)
ax.legend(fontsize=7)
ax.set_title("Podíly: start, zastavení, rezerva šablony")
ax = axs[1, 0]
ax.plot(labels, [r[2] for r in rests], "o-", color=C_LO, label="L1 klid")
ax.plot(labels, [r[3] for r in rests], "o-", color=C_UP, label="L3 klid")
ax.plot(labels, [s[0] for s in stops], "s--", color=C_LO, label="L1 při stopu")
ax.plot(labels, [s[1] for s in stops], "s--", color=C_UP, label="L3 při stopu")
ax.set_ylabel("pF")
ax.legend(fontsize=7, ncol=2)
ax.set_title("Absolutní signál kapaliny v klidu a při stopu")
ax = axs[1, 1]
air_push = []
refills = []
for c in range(len(bounds) - 1):
    refills.append(sum(1 for k in range(bounds[c], bounds[c + 1])
                       if re.search(r"Strikacka prazdna|Vzduch dosel", events[k][1])))
for i, s in enumerate(stops):
    first = 7.0 + 10.0 * refills[i]
    air_push.append(first - s[4])
ax.bar(labels, [3.0] * N, color="#ffbb78", label="předtlak 3 ml")
ax.bar(labels, air_push, bottom=[3.0] * N, color=C_UP, alpha=0.7, label="vzduch při tlačení")
for i, a in enumerate(air_push):
    ax.text(i, 3 + a + 0.2, f"{3 + a:.1f}", ha="center", fontsize=7)
ax.set_ylabel("vzduch [ml]")
ax.legend(fontsize=7)
ax.set_title("Spotřeba vzduchu na vytlačení (jen informativně)")
fig.tight_layout()
fig.savefig(f"{OUT}/obr6_vysledky.png")

# ========== obr7: šum v klidu a při tlačení ==========
fig, ax = plt.subplots(figsize=(10, 3.8))
sd_k1, sd_k3, sd_w1, sd_w3 = [], [], [], []
for c in cycles:
    k = [x for x in samples[c] if x[1] == "k"]
    sd_k1.append(np.std([x[3] for x in k]))
    sd_k3.append(np.std([x[4] for x in k]))
    t, l1, l3, *_ = det[c]
    # šum = odchylka od klouzavého průměru 12 vzorků
    def hp(v):
        return np.std(v[6:-6] - np.convolve(v, np.ones(12) / 12, "same")[6:-6])
    sd_w1.append(hp(l1))
    sd_w3.append(hp(l3))
xx = np.arange(len(cycles))
ax.bar(xx - 0.3, sd_k1, 0.2, color=C_LO, alpha=0.5, label="C1 klid")
ax.bar(xx - 0.1, sd_k3, 0.2, color=C_UP, alpha=0.5, label="C3 klid")
ax.bar(xx + 0.1, sd_w1, 0.2, color=C_LO, label="C1 tlačení (vf)")
ax.bar(xx + 0.3, sd_w3, 0.2, color=C_UP, label="C3 tlačení (vf)")
ax.set_xticks(xx)
ax.set_xticklabels(labels)
ax.set_ylabel("směrodatná odchylka [pF]")
ax.set_title("Šum vzorků (klid: 2 s před předtlakem; tlačení: odchylka od průměru 0,6 s)")
ax.legend(fontsize=7, ncol=4)
fig.tight_layout()
fig.savefig(f"{OUT}/obr7_sum.png")

# ========== obr8: roztok, residual ==========
fig, ax = plt.subplots(figsize=(10, 3.6))
phys = [60.0] * K0 + [60.0 - 4.25 * (i + 1) for i in range(N - 1 - K0)]
resid = [100.0] * K0 + [100.0 * 4.0 / VIAL * 0.5 ** i for i in range(N - K0)]
ax.step(range(N), phys + [phys[-1]], where="post", color=C_LO, label="physio_vol [ml]")
ax.set_xticks(range(N))
ax.set_xticklabels(labels)
ax.set_ylabel("roztok ve stříkačce po dávce [ml]", color=C_LO)
real = [100.0] * K0 + [vol[K0] / VIAL * 100]
for k in range(K0 + 1, N):
    real.append(real[-1] * vol[k] / (vol[k - 1] + 4.25))
ax2 = ax.twinx()
ax2.semilogy(range(N), resid, "o-", color=C_UP, label="residual na displeji (×0,5)")
ax2.semilogy(range(N), real, "s--", color="k", ms=4,
             label="ze změřených výšek" if HAVE_H else "zbytek 4,0 ml (8,25 ml po dávce)")
ax2.set_ylabel("residual po vytlačení [%] (log)", color=C_UP)
ax2.grid(False)
ax2.legend(fontsize=7, loc="upper right")
ax.set_title("Roztok ve stříkačce a residual po vytlačení (displej vs. změřené zbytky)")
fig.tight_layout()
fig.savefig(f"{OUT}/obr8_roztok_residual.png")

# ========== obr9: Fáze 1 – koše a okno kolem doplnění vzduchu ==========
def f1_bins(path):
    txt = open(path, encoding="utf-8", errors="replace").read()
    d = [float(x) for x in re.search(r"suche hodnoty: C1=([\d.]+) C3=([\d.]+)", txt).groups()]
    pw = [(int(m[1]), float(m[2]) - d[0], float(m[3]) - d[1]) for m in
          re.finditer(r"-> 1;(\d+);[pw];[\d.]+;([\d.]+);[^;]*;([\d.]+)", txt)]
    nb = len(pw) // BIN
    o = len(pw) - nb * BIN
    t = np.array([pw[o + i * BIN + BIN - 1][0] for i in range(nb)]) / 1000.0
    b1 = np.array([np.mean([x[1] for x in pw[o + i * BIN:o + (i + 1) * BIN]]) for i in range(nb)])
    b3 = np.array([np.mean([x[2] for x in pw[o + i * BIN:o + (i + 1) * BIN]]) for i in range(nb)])
    w1 = np.array([b1[max(0, i - WIN + 1):i + 1].mean() for i in range(nb)])
    w3 = np.array([b3[max(0, i - WIN + 1):i + 1].mean() for i in range(nb)])
    return t, b3 / b1, w3 / w1


runs = [(LOG, "tento běh")] + ([(REF, "běh 14:02")] if REF else [])
fig, axs = plt.subplots(1, len(runs), figsize=(6 * len(runs), 4), squeeze=False)
for ax, (path, name) in zip(axs[0], runs):
    t, qb, qw = f1_bins(path)
    gap = np.where(np.diff(t) > 2)[0]
    ax.plot(t, qb, ".-", color="#aaa", lw=0.8, label="koš 0,6 s (okamžitě)")
    ax.plot(t, qw, "o-", color=C_Q, ms=3, label="okno 4,8 s (rozhoduje)")
    for g in gap:
        ax.axvspan(t[g], t[g + 1], color="#ff9896", alpha=0.3, lw=0)
        ax.text((t[g] + t[g + 1]) / 2, 0.85, "doplnění\nvzduchu", ha="center", fontsize=8)
    ax.axhline(Q_STOP, color="k", ls="--", lw=0.8)
    ax.set_ylim(0.2, 1.0)
    ax.set_xlabel("t od začátku klidu [s]")
    ax.set_ylabel("L3/L1")
    ax.set_title(f"Fáze 1 – {name}")
    ax.legend(fontsize=7, loc="lower left")
fig.tight_layout()
fig.savefig(f"{OUT}/obr9_faze1_doplneni.png")

# ---------- tabulky pro text ----------
print(f"celkem {total:.1f} s; priprava do 1. tlaceni {prep_end - T0:.1f} s, cekani v priprave {sum(prep_waits):.1f} s")
print(f"obsluha v cyklech {sum(operator):.1f} s ({len(operator)} cekani)")
print("cyk | trvani | stroj | obsluha | vyrov nasati klid predtl tlaceni dopl odtl roztok ustal plneni | tlac_det_s")
for i in range(len(cycles)):
    d = cyc_seg[i][-1][2] - cyc_seg[i][0][1]
    ob = seg_sum(i, "měření obsluhou") + seg_sum(i, "potvrzení obsluhou")
    parts = [seg_sum(i, n) for n in order[:10]]
    print(f"{labels[i]:3s} | {d:6.1f} | {d - ob:5.1f} | {ob:5.1f} | " +
          " ".join(f"{p:5.1f}" for p in parts) + f" | {t_stop[cycles[i]] - 6.5:5.1f}")
print("cyk h V | klid C1 C3 L1 L3 q | stop L1 L3 q q3max vzduch | emul L1 L3 q | sd klid C1 C3 | vf C1 C3")
for i, c in enumerate(cycles):
    t, l1, l3, bt, w1, w3, full = det[c]
    r, s = rests[i], stops[i]
    print(f"{labels[i]:3s} {heights[i] if HAVE_H else 0:.1f} {vol[i]:.2f} | " + " ".join(f"{v:.3f}" for v in r) + " | " +
          " ".join(f"{v:.3f}" for v in s) + f" | {w1[-1]:.3f} {w3[-1]:.3f} {w3[-1] / w1[-1]:.3f} | "
          f"{sd_k1[i]:.3f} {sd_k3[i]:.3f} | {sd_w1[i]:.3f} {sd_w3[i]:.3f} | max L1 {w1[full].max():.3f} L3 {w3[full].max():.3f}")
if HAVE_H:
    print(f"vyska {np.mean(heights):.3f} +- {np.std(heights, ddof=1):.3f}  min {min(heights)} max {max(heights)}")
q_all = [s_[2] for s_ in stops[K0:]]
print(f"stop q {np.mean(q_all):.4f} +- {np.std(q_all, ddof=1):.4f}")
print(f"objem {np.mean(vol):.3f} +- {np.std(vol, ddof=1):.3f}")
print("air_push", [round(a, 1) for a in air_push])
print("residual real", [f"{r:.5f}" for r in real])
