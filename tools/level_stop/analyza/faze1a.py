# Fáze 1a (předvytlačení): okno detektoru L1, L3, L3/L1 v čase s otevřeným
# pacientem, hranice předstopu (L3/L1 <= 0,80).
# Použití: python3 faze1a.py <obr.png> <log>:<popis> [<log>:<popis> ...]
import re
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

BIN, WIN = 12, 8
plt.rcParams.update({"figure.dpi": 110, "font.size": 9, "axes.grid": True, "grid.alpha": 0.3})


def series(path):
    txt = open(path, encoding="utf-8", errors="replace").read()
    d = [float(x) for x in re.search(r"suche hodnoty: C1=([\d.]+) C3=([\d.]+)", txt).groups()]
    smp = r"-> 1;\d+;%s;([\d.]+);([\d.]+);[^;]*;([\d.]+)"
    cut = txt.find("PREDVYTLACENI")
    head = txt if cut < 0 else txt[:cut]
    pw = [(float(m[1]), float(m[2]) - d[0], float(m[3]) - d[1]) for m in
          re.finditer(smp % "[pw]", head)]
    if cut >= 0:               # vzorek, na kterém detektor zastavil, je v logu až za zprávou ('e')
        m = re.search(smp % "e", txt[cut:])
        pw.append((float(m[1]), float(m[2]) - d[0], float(m[3]) - d[1]))
    b1, b3 = [], []
    o = len(pw) % BIN          # koše zarovnané na poslední vzorek (= předstop / stop)
    for i in range(len(pw) // BIN):
        ch = pw[o + i * BIN:o + (i + 1) * BIN]
        b1.append(np.mean([x[1] for x in ch]))
        b3.append(np.mean([x[2] for x in ch]))
    b1, b3 = np.array(b1), np.array(b3)
    w1 = np.array([b1[max(0, i - WIN + 1):i + 1].mean() for i in range(len(b1))])
    w3 = np.array([b3[max(0, i - WIN + 1):i + 1].mean() for i in range(len(b1))])
    t = (np.arange(len(b1)) + 1) * BIN * 0.05
    return t, w1, w3


OUT = sys.argv[1]
fig, axs = plt.subplots(2, 1, figsize=(10, 6.5), sharex=True)
for arg, col in zip(sys.argv[2:], ["#d62728", "#1f77b4", "#2ca02c"]):
    path, name = arg.split(":", 1)
    t, w1, w3 = series(path)
    ok = np.arange(len(t)) >= WIN - 1
    q = w3 / w1
    pre = np.where(ok & (q <= 0.80))[0]
    axs[0].plot(t[ok], w1[ok], color=col, lw=1.2, label=f"{name}: L1")
    axs[0].plot(t[ok], w3[ok], color=col, lw=1.2, ls="--", label=f"{name}: L3")
    axs[1].plot(t[ok], q[ok], color=col, lw=1.2, label=name)
    if len(pre):
        axs[1].plot(t[pre[0]], q[pre[0]], "o", color=col, ms=7)
        print(f"{name}: predstop t={t[pre[0]]:.1f} s q={q[pre[0]]:.3f} L1={w1[pre[0]]:.2f} "
              f"L3={w3[pre[0]]:.2f} L3/maxL3={w3[pre[0]] / w3[ok][:pre[0] - WIN + 2].max():.3f}")
    if len(pre):
        k = int(np.where(ok)[0][0])
        print(f"{name}: plato q (okno) min {q[k:pre[0] - 10].min():.3f} "
              f"(bez posledních 10 košů před předstopem)")
axs[0].set_ylabel("okno L [pF]")
axs[0].legend(fontsize=7, ncol=2)
axs[0].set_title("Fáze 1a – okno detektoru (jen vzorky s otevřeným pacientem)")
axs[1].axhline(0.80, color="k", ls=":", lw=0.8)
axs[1].axhline(0.37, color="k", ls="--", lw=0.8)
axs[1].set_ylabel("okno L3/L1")
axs[1].set_xlabel("čas s otevřeným pacientem [s] (doplnění vzduchu vynechána)")
axs[1].legend(fontsize=7)
fig.tight_layout()
fig.savefig(OUT)
