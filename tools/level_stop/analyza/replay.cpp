// Prehrani logu sketche level_stop pres PRODUKCNI LevelDetector (na PC).
// Preklad (z korene repozitare):
//   g++ -std=c++11 -Itools/level_stop/analyza/host_stub -I.
//       tools/level_stop/analyza/replay.cpp level_detector.cpp -o replay
// Pouziti: ./replay [-g<zisk>] <log1> [log2 ...] - pro kazdy cyklus porovna STOP
// v logu s okamzikem, kdy zastavi produkcni detektor. Detektor dostava
// prispevek kapaliny (C - sucha hodnota z radku '# suche hodnoty:'),
// -g0.5 zeslabi prispevek kapaliny (test nezavislosti na zisku).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "level_detector.h"
static const char *NAMES[] = {"-", "podil", "sablona", "vrchol", "SKOK", "po_doplneni", "PREDSTOP"};
int main(int argc, char **argv) {
    float gain = 1.0f;
    for (int a = 1; a < argc; a++) {
        if (!strncmp(argv[a], "-g", 2)) { gain = (float)atof(argv[a] + 2); continue; }
        float dry1 = 0.0f, dry3 = 0.0f;
        FILE *f = fopen(argv[a], "r");
        if (!f) { perror(argv[a]); return 1; }
        char line[512];
        LevelDetector det, pre;          // pre = Faze 1a (predstop zapnut)
        long preT = -1; float preQ = 0, preL1 = 0, pushed = 0, prevMl = -1, preAir = -1;
        int cyc = -1; char prev = 0; bool done = false; long logStop = -1;
        bool stopNext = false;
        long hit = -1; LevelResult res = LVL_NONE; unsigned fit = 0; float q = 0, c3n = 0;
        auto report = [&]() {
            if (cyc > 0)
                printf("%s c%d: log STOP t=%ld | replay %s t=%ld  (rozdil %ld ms) L3/max=%.3f fit=%u qmax=%.3f\n",
                       argv[a], cyc, logStop, NAMES[res], hit, hit - logStop, c3n, fit, q);
            if (cyc > 0)
                printf("    predstop t=%ld q=%.3f L1=%.2f | vzduch od predstopu do stopu %.2f ml\n",
                       preT, preQ, preL1, preT >= 0 ? pushed - preAir : -1.0f);
        };
        while (fgets(line, sizeof line, f)) {
            char *p = strstr(line, "-> ");
            p = p ? p + 3 : line;
            char *sh = strstr(p, "suche hodnoty: C1=");
            if (sh) { sscanf(sh, "suche hodnoty: C1=%f C3=%f", &dry1, &dry3); continue; }
            // produkcni firmware: vzorek, na kterem detektor zastavil, se
            // zapise az PO hlaseni (uz s fazi 'e') - je to prvni vzorek po nem
            if (strstr(p, "KRITICKA HLADINA") || strstr(p, "SKOK C1")
                    || strstr(p, "PREDVYTLACENI")) {
                if (logStop < 0) stopNext = true;
                continue;
            }
            if (!strncmp(p, "# STOP", 6) || !strncmp(p, "# *** SKOK", 10)) {
                char *t = strstr(p, "@ t=");
                if (t && logStop < 0) logStop = atol(t + 4);
                continue;
            }
            int c; long t; char ph; float ml, c1, c2, c3;
            if (sscanf(p, "%d;%ld;%c;%f;%f;%f;%f", &c, &t, &ph, &ml, &c1, &c2, &c3) != 7 || c == 0) continue;
            if (c != cyc) { report(); cyc = c; det.reset(); pre.reset(); pre.setPreStop(true); preT = -1; pushed = 0; prevMl = -1; preAir = -1; prev = 0; done = false; logStop = -1; hit = -1; res = LVL_NONE; }
            bool flow = (ph == 'p' || ph == 'w');
            if (stopNext) { stopNext = false; logStop = t; flow = true; ph = prev; }
            if (prevMl >= 0 && ml < prevMl && !done) pushed += prevMl - ml;
            prevMl = ml;
            if (flow && !(prev == 'p' || prev == 'w')) { det.flowBreak(); pre.flowBreak(); }
            prev = ph;
            if (!flow || done) continue;
            if (preT < 0) {
                LevelResult rp = pre.feed((c1 - dry1) * gain, (c3 - dry3) * gain);
                if (rp == LVL_PRE_STOP) { preT = t; preQ = pre.winC3() / pre.winC1(); preL1 = pre.winC1(); preAir = pushed; }
                else if (rp != LVL_NONE) preT = -2;   // jiny vysledek driv nez predstop
            }
            LevelResult r = det.feed((c1 - dry1) * gain, (c3 - dry3) * gain);
            if (r != LVL_NONE) { done = true; res = r; hit = t; fit = det.fitFlags(); q = det.qAtMax(); c3n = det.winC3() / det.maxC3(); }
        }
        report();
        fclose(f);
    }
}
