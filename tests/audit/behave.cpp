// Behaviour checks for the PolyQuanta audit. Drives the real module code.
#include "harness_common.hpp"

static std::string noteStr(float v, int N = 12, float period = 1.f) {
    // Describe a 1 V/oct voltage as nearest 12-TET note + cents.
    float semis = v * 12.f; int n = (int)std::lround(semis); float dev = (semis - n) * 100.f;
    char buf[64]; std::snprintf(buf, sizeof buf, "%s%d%+.0f", NN[pmod(n, 12)], 4 + (int)std::floor(n / 12.0), dev);
    (void)N; (void)period; return buf;
}

static const char* POS[2] = {"Pre", "Post"};
static const char* RND[4] = {"Dir", "Nearest", "Up", "Down"};

// ---------------------------------------------------------------------------
// A: jump from 0 V to a held voltage, report output at sample 1, 2 and after 200 samples.
static void sectionA(bool emulateFix) {
    std::printf("\n=== A: held inputs, 12-EDO, stickiness 5c, %s ===\n", emulateFix ? "WITH prevUseCustomScale fix emulated" : "current code");
    struct Case { const char* label; bool major; float v; };
    const float c = 1.f / 1200.f;
    Case cases[] = {
        {"chromatic C4+10c", false, 10 * c}, {"chromatic C4+30c", false, 30 * c},
        {"chromatic C4-10c", false, -10 * c}, {"chromatic C4+1c", false, 1 * c},
        {"Cmaj E4 exact", true, 4.f / 12.f}, {"Cmaj D#4 (off-scale)", true, 3.f / 12.f},
        {"Cmaj G4 exact", true, 7.f / 12.f}, {"Cmaj F4+20c", true, 5.f / 12.f + 20 * c},
    };
    for (int pos = 0; pos < 2; ++pos) for (int rm = 0; rm < 4; ++rm) {
        std::printf("-- %s / %s\n", POS[pos], RND[rm]);
        for (auto& k : cases) {
            H h; h.cfgEDO(12, 0, k.major ? maskFrom(12, {0,2,4,5,7,9,11}) : allOn(12));
            h.mode(pos, rm, 5.f);
            if (emulateFix) h.m->prevUseCustomScale = true;
            h.setIn(0.f); for (int i = 0; i < 20; ++i) h.step();
            h.setIn(k.v); h.step(); float o1 = h.out(); h.step(); float o2 = h.out();
            for (int i = 0; i < 200; ++i) h.step(); float of = h.out();
            std::printf("   %-24s in=%-9s  s1=%-9s s2=%-9s held=%-9s\n", k.label, noteStr(k.v).c_str(), noteStr(o1).c_str(), noteStr(o2).c_str(), noteStr(of).c_str());
        }
    }
}

// ---------------------------------------------------------------------------
// B: sweep every root; check outputs land on root-relative allowed steps and (Nearest) match a reference.
struct Sys { const char* name; int N; float period; std::vector<uint8_t> mask; };
static void sectionB() {
    std::printf("\n=== B: root sweep, ramp -1.2..+1.2 V, 2 samples/point, stick 5c ===\n");
    std::vector<Sys> systems;
    systems.push_back({"12-EDO major", 12, 1.f, maskFrom(12, {0,2,4,5,7,9,11})});
    systems.push_back({"12-EDO min-pent", 12, 1.f, maskFrom(12, {0,3,5,7,10})});
    auto mosMask = [](int N, int g, int m) -> std::vector<uint8_t> { std::vector<uint8_t> k((size_t)N, 0); for (int p : hi::music::mos::generateCycle(N, g, m)) k[(size_t)p] = 1; return k; };
    systems.push_back({"19-EDO MOS g11 7n", 19, 1.f, mosMask(19, 11, 7)});
    systems.push_back({"24-EDO 7n g14", 24, 1.f, mosMask(24, 14, 7)});
    systems.push_back({"31-EDO MOS g18 7n", 31, 1.f, mosMask(31, 18, 7)});
    systems.push_back({"53-EDO MOS g31 7n", 53, 1.f, mosMask(53, 31, 7)});
    systems.push_back({"120-EDO MOS g71 7n", 120, 1.f, mosMask(120, 71, 7)});
    systems.push_back({"TET CarlosAlpha 9 (5n)", 9, std::log2(1.5f), maskFrom(9, {0,2,4,5,7})});
    systems.push_back({"TET BP 13 (lambda)", 13, std::log2(3.f), maskFrom(13, {0,2,3,4,6,7,9,10,12})});
    for (auto& s : systems) {
        for (int pos = 0; pos < 2; ++pos) for (int rm = 0; rm < 4; ++rm) {
            long viol = 0, nearMis = 0, pts = 0, beyondOne = 0; int rootsWithViol = 0;
            for (int root = 0; root < s.N; ++root) {
                H h; if (s.period == 1.f) h.cfgEDO(s.N, root, s.mask); else h.cfgTET(s.N, s.period, root, s.mask);
                h.mode(pos, rm, 5.f); h.noSlew();
                long vBefore = viol;
                const float dv = s.period / (s.N * 16.f);
                for (float v = -1.2f; v <= 1.2f; v += dv) {
                    h.setIn(v); h.step(); h.step();
                    float o = h.out(); ++pts;
                    double fsOut = (double)o * s.N / s.period; int so = (int)std::lround(fsOut);
                    bool onGrid = std::fabs(fsOut - so) < 1e-3;
                    bool allowed = onGrid && s.mask[(size_t)pmod(so - root, s.N)];
                    if (!allowed) { ++viol; continue; }
                    // reference nearest allowed step to the input
                    double fs = (double)v * s.N / s.period; double best = 1e9; int bs = 0;
                    for (int k = (int)std::floor(fs) - s.N - 1; k <= (int)std::ceil(fs) + s.N + 1; ++k)
                        if (s.mask[(size_t)pmod(k - root, s.N)] && std::fabs(k - fs) < best) { best = std::fabs(k - fs); bs = k; }
                    if (rm == 1 && std::fabs(std::fabs(so - fs) - best) > 1e-3) ++nearMis;
                    // count outputs more than one allowed degree away from the nearest (any mode)
                    int degAway = 0; { int lo = std::min(so, bs), hi = std::max(so, bs); for (int k = lo + 1; k <= hi; ++k) if (s.mask[(size_t)pmod(k - root, s.N)]) ++degAway; }
                    if (degAway > 1) ++beyondOne;
                    (void)bs;
                }
                if (viol > vBefore) ++rootsWithViol;
            }
            std::printf("  %-24s %-4s %-7s pts=%7ld offScale=%ld (roots %d)  nearestMismatch=%ld  >1 degree from nearest=%ld\n",
                        s.name, POS[pos], RND[rm], pts, viol, rootsWithViol, nearMis, beyondOne);
        }
    }
}

// ---------------------------------------------------------------------------
// C: Degrees submenu labels vs sounding pitch. Label code copied verbatim from PolyQuanta.cpp:4767-4793.
static std::string getNoteName(int deg, int root, int N, int displayIndex) {
    const char* noteNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    int actualPC = (deg + root) % N;
    float note12Float = (actualPC * 12.0f) / N;
    int note12 = (int)std::round(note12Float);
    if (note12 < 0) note12 += 12;
    note12 = note12 % 12;
    float cents = (note12Float - note12) * 100.0f;
    if (cents > 50.0f) cents -= 100.0f;
    if (cents < -50.0f) cents += 100.0f;
    if (std::abs(cents) <= 5.0f) {
        if (std::abs(cents) < 0.1f) return rack::string::f("%d (%s)", displayIndex + 1, noteNames[note12]);
        return rack::string::f("%d (%s %+.0f¢)", displayIndex + 1, noteNames[note12], cents);
    }
    return rack::string::f("%d", displayIndex + 1);
}
static void sectionC() {
    std::printf("\n=== C: Degrees submenu labels vs sounding pitch class ===\n");
    struct T { const char* name; int N; float period; };
    T sysz[] = {{"12-EDO", 12, 1.f}, {"24-EDO", 24, 1.f}, {"TET Carlos Alpha 9", 9, std::log2(1.5f)}, {"TET BP 13", 13, std::log2(3.f)}};
    for (auto& t : sysz) {
        int badRoots = 0, namedRows = 0, wrongRows = 0;
        std::string example;
        for (int root = 0; root < t.N; ++root) {
            int wrongHere = 0;
            for (int i = 0; i < t.N; ++i) {
                int deg = (i - root + t.N) % t.N;                     // as in the menu (4914-4916)
                std::string label = getNoteName(deg, 0, t.N, i);
                // Which pitch sounds when only row i is enabled. Sweep inputs across the first period and
                // keep the output that lies inside it: with a non-octave period the same degree repeats at
                // other 12-TET names (e.g. C, G, D for a fifth period), so the period-0 instance is the one
                // the label describes.
                H h; std::vector<uint8_t> mk((size_t)t.N, 0); mk[(size_t)i] = 1;
                if (t.period == 1.f) h.cfgEDO(t.N, root, mk); else h.cfgTET(t.N, t.period, root, mk);
                h.mode(1, 1, 0.f); h.noSlew();
                float o = 0.f;
                for (int k = 0; k < 64; ++k) {
                    h.setIn(t.period * k / 64.f); h.step(); h.step();
                    float y = h.out();
                    if (y > -1e-5f && y < t.period - 1e-5f) { o = y; break; }
                }
                float semis = o * 12.f; int n = (int)std::lround(semis); float dev = (semis - n) * 100.f;
                std::string sounding = std::fabs(dev) <= 5.f ? std::string(NN[pmod(n, 12)]) : std::string("(micro)");
                size_t p = label.find('(');
                if (p == std::string::npos) continue;            // label shows only a number
                ++namedRows;
                std::string lname = label.substr(p + 1); lname = lname.substr(0, lname.find_first_of(" )"));
                if (lname != sounding) { ++wrongRows; ++wrongHere;
                    if (example.empty()) example = rack::string::f("root=%d row %d label \"%s\" but sounds %s (%+.0fc)", root, i + 1, label.c_str(), NN[pmod(n,12)], dev); }
            }
            if (wrongHere) ++badRoots;
        }
        std::printf("  %-20s roots with wrong names: %d/%d, named rows wrong: %d/%d  e.g. %s\n", t.name, badRoots, t.N, wrongRows, namedRows, example.c_str());
    }
    // print the full 12-EDO root=D table for the report
    std::printf("  12-EDO root=2 (D), major mask: row label -> sounding\n");
    for (int i = 0; i < 12; ++i) {
        std::string label = getNoteName((i - 2 + 12) % 12, 0, 12, i);
        std::printf("    row %2d  label %-8s  toggles mask[%d] -> pitch class %s\n", i + 1, label.c_str(), i, NN[(i + 2) % 12]);
    }
}

// ---------------------------------------------------------------------------
// D: MOS detection on the status line (detectCurrentMOS, PolyQuanta.cpp:3216)
static void sectionD() {
    std::printf("\n=== D: MOS detection (status line) ===\n");
    struct M { const char* name; int N; std::vector<int> d; };
    std::vector<M> ms = {
        {"12 Ionian/major", 12, {0,2,4,5,7,9,11}}, {"12 Dorian", 12, {0,2,3,5,7,9,10}}, {"12 Phrygian", 12, {0,1,3,5,7,8,10}},
        {"12 Lydian", 12, {0,2,4,6,7,9,11}}, {"12 Mixolydian", 12, {0,2,4,5,7,9,10}}, {"12 Aeolian", 12, {0,2,3,5,7,8,10}},
        {"12 Locrian", 12, {0,1,3,5,6,8,10}}, {"12 maj pentatonic", 12, {0,2,4,7,9}}, {"12 min pentatonic", 12, {0,3,5,7,10}},
        {"19 meantone major", 19, {0,3,6,8,11,14,17}}, {"31 meantone major", 31, {0,5,10,13,18,23,28}},
        {"22 porcupine 7", 22, {0,3,6,9,12,15,18}},
    };
    for (auto& x : ms) {
        H h; std::vector<uint8_t> mk((size_t)x.N, 0); for (int d : x.d) mk[(size_t)d] = 1; h.cfgEDO(x.N, 0, mk);
        int M_ = 0, G = 0; bool ok = hi::music::mos::detectCurrentMOS(h.m, M_, G);
        std::printf("  %-22s -> %s", x.name, ok ? "MOS" : "not detected");
        if (ok) std::printf(" %d/gen %d", M_, G);
        std::printf("   isMOS()=%d\n", (int)hi::music::mos::isMOS(x.d, x.N));
    }
}

// ---------------------------------------------------------------------------
// E: preset scale tables: mask length, and whether the status line names each preset correctly.
static void sectionE() {
    std::printf("\n=== E: preset scale tables (EDO 1..120) ===\n");
    int totalScales = 0, lenMismatch = 0, misnamed = 0, edosWithMisnamed = 0;
    std::vector<std::string> examples;
    for (int N = 1; N <= 120; ++N) {
        const hi::music::Scale* sc = hi::music::scalesEDO(N); int n = hi::music::numScalesEDO(N);
        int misHere = 0;
        for (int i = 0; i < n; ++i) {
            ++totalScales;
            if ((int)sc[i].mask.size() != N) { ++lenMismatch; if (examples.size() < 12) examples.push_back(rack::string::f("%d-EDO '%s' mask len %d", N, sc[i].name, (int)sc[i].mask.size())); }
            std::vector<uint8_t> mk = sc[i].mask; mk.resize((size_t)N, 0);   // what selectPresetScale stores (4540-4543)
            const hi::music::Scale* d = hi::music::scale::detectMatchingScale(mk, N);
            if (d != &sc[i]) { ++misnamed; ++misHere; if (examples.size() < 30) examples.push_back(rack::string::f("%d-EDO select '%s' -> status shows '%s'", N, sc[i].name, d ? d->name : "Custom")); }
        }
        if (misHere) ++edosWithMisnamed;
    }
    std::printf("  scales=%d  maskLen!=N: %d  status shows a different name: %d (in %d EDOs)\n", totalScales, lenMismatch, misnamed, edosWithMisnamed);
    for (auto& e : examples) std::printf("    %s\n", e.c_str());
}

// ---------------------------------------------------------------------------
// F: mask resampling on EDO change. resampleMask copied verbatim from PolyQuanta.cpp:4284-4294.
static std::vector<uint8_t> resampleMask(const std::vector<uint8_t>& src, int Ndst) {
    std::vector<uint8_t> dst((size_t)Ndst, 0);
    int Nsrc = (int)src.size();
    if (Nsrc <= 0 || Ndst <= 0) return dst;
    for (int i = 0; i < Nsrc; ++i) if (src[(size_t)i]) {
        int j = (int)std::round((double)i * (double)Ndst / (double)Nsrc);
        if (j >= Ndst) j = Ndst - 1;
        dst[(size_t)j] = 1;
    }
    return dst;
}
static void sectionF() {
    std::printf("\n=== F: resample on EDO change (major scale from 12-EDO, root C) ===\n");
    std::vector<uint8_t> maj = maskFrom(12, {0,2,4,5,7,9,11});
    int targets[] = {5, 7, 10, 17, 19, 22, 24, 31, 41, 53, 72, 120};
    for (int Nd : targets) {
        auto d = resampleMask(maj, Nd);
        int cnt = 0; double maxErr = 0; std::string degs;
        for (int j = 0; j < Nd; ++j) if (d[(size_t)j]) { ++cnt; degs += rack::string::f("%.0f ", 1200.0 * j / Nd); }
        for (int i = 0; i < 12; ++i) if (maj[(size_t)i]) { int j = (int)std::round((double)i * Nd / 12.0); double e = std::fabs(1200.0 * std::min(j, Nd - 1) / Nd - 100.0 * i); maxErr = std::max(maxErr, e); }
        std::printf("  12->%3d: notes %d/7, max pitch move %.1fc, cents: %s\n", Nd, cnt, maxErr, degs.c_str());
    }
    auto rt = resampleMask(resampleMask(maj, 5), 12); int c2 = 0; for (auto b : rt) c2 += b;
    std::printf("  round trip 12->5->12: %d/7 notes survive\n", c2);
    auto rt2 = resampleMask(resampleMask(maj, 19), 12); bool same = rt2 == maj;
    std::printf("  round trip 12->19->12 identical: %s\n", same ? "yes" : "no");
    // wrap clamp: degree 11 at 12->5 rounds to 5 (== octave) but is clamped to 4
    auto ch = resampleMask(allOn(12), 5); std::printf("  chromatic 12->5: "); for (auto b : ch) std::printf("%d", (int)b); std::printf("\n");
    std::printf("  B (11/12 of octave) at 12->5: round(4.58)=5 -> clamped to j=4 (960c) instead of wrapping to 0\n");
}

// ---------------------------------------------------------------------------
// G: switching EDO->TET leaves a 12-entry mask; quantizer silently goes chromatic.
static void sectionG() {
    std::printf("\n=== G: EDO 12 major, then TET preset Carlos Alpha (9 steps) via menu ===\n");
    H h; h.cfgEDO(12, 0, maskFrom(12, {0,2,4,5,7,9,11})); h.mode(1, 1, 0.f);
    // TET preset menu action (PolyQuanta.cpp:4950-4955) touches only tuningMode/tetSteps/tetPeriodOct/rootNote
    h.m->tuningMode = 1; h.m->tetSteps = 9; h.m->tetPeriodOct = std::log2(1.5f); h.m->rootNote %= 9;
    std::set<int> pcs;
    for (float v = 0.f; v < 0.585f; v += 0.002f) { h.setIn(v); h.step(); h.step(); pcs.insert(pmod((int)std::lround(h.out() * 9 / std::log2(1.5f)), 9)); }
    std::printf("  mask size %d vs N=9 -> distinct output steps per period: %d (all 9 = chromatic fallback)\n", (int)h.m->customMaskGeneric.size(), (int)pcs.size());
}

// ---------------------------------------------------------------------------
// H: chatter around a boundary.
static void sectionH(bool emulateFix) {
    std::printf("\n=== H: chatter, input = C#4 midpoint (C4+50c) + 3c sine, 4800 samples, %s ===\n", emulateFix ? "fix emulated" : "current code");
    for (int pos = 0; pos < 2; ++pos) for (int rm = 0; rm < 4; ++rm) for (float st : {0.f, 5.f, 20.f}) {
        H h; h.cfgEDO(12, 0, allOn(12)); h.mode(pos, rm, st); h.noSlew(); if (emulateFix) h.m->prevUseCustomScale = true;
        int changes = 0; float prev = 1e9f; std::set<int> outs;
        for (int k = 0; k < 4800; ++k) {
            float v = (50.f + 3.f * std::sin(2.f * 3.14159265f * k / 480.f)) / 1200.f;
            h.setIn(v); h.step(); float o = h.out();
            if (prev < 1e8f && std::fabs(o - prev) > 1e-5f) ++changes; prev = o; outs.insert((int)std::lround(o * 1200));
        }
        std::printf("  %-4s %-7s stick %4.0fc: output changes=%5d  distinct outputs(c)=", POS[pos], RND[rm], st, changes);
        for (int x : outs) std::printf("%d ", x); std::printf("\n");
    }
}

// ---------------------------------------------------------------------------
// I: sequencer steps through C major (no slew), fix emulated, to expose the latent Post threshold.
static void sectionI(bool emulateFix) {
    std::printf("\n=== I: sequencer C4 E4 G4 C5 G4 E4 C4 (exact volts, no slew), C major, stick 5c, %s ===\n", emulateFix ? "fix emulated" : "current code");
    float seq[] = {0.f, 4/12.f, 7/12.f, 1.f, 7/12.f, 4/12.f, 0.f};
    for (int pos = 0; pos < 2; ++pos) for (int rm = 0; rm < 4; ++rm) {
        H h; h.cfgEDO(12, 0, maskFrom(12, {0,2,4,5,7,9,11})); h.mode(pos, rm, 5.f); h.noSlew(); if (emulateFix) h.m->prevUseCustomScale = true;
        std::printf("  %-4s %-7s:", POS[pos], RND[rm]);
        for (float v : seq) { h.setIn(v); for (int i = 0; i < 100; ++i) h.step(); std::printf(" %s", noteStr(h.out()).c_str()); }
        std::printf("\n");
    }
}

// ---------------------------------------------------------------------------
// J: slewed glide C4->G4 (Post, 100 ms slew) — where does the output land after arrival.
static void sectionJ() {
    std::printf("\n=== J: Post, 50 ms slew on ch1, glide C4->G4 and back, C major, stick 5c (current code) ===\n");
    for (int rm = 0; rm < 4; ++rm) {
        H h; h.cfgEDO(12, 0, maskFrom(12, {0,2,4,5,7,9,11})); h.mode(1, rm, 5.f);
        h.m->params[PolyQuanta::SL_PARAM[0]].setValue(hi::ui::ExpTimeQuantity::secToKnob(0.05f));
        h.setIn(0.f); for (int i = 0; i < 9600; ++i) h.step();
        h.setIn(7 / 12.f); std::set<std::string> seen; std::string trail;
        float last = -99; for (int i = 0; i < 9600; ++i) { h.step(); float o = h.out(0); if (std::fabs(o - last) > 1e-5f) { trail += " " + noteStr(o); last = o; } }
        std::printf("  %-7s up  : %s\n", RND[rm], trail.c_str());
        h.setIn(0.f); trail.clear(); last = -99;
        for (int i = 0; i < 9600; ++i) { h.step(); float o = h.out(0); if (std::fabs(o - last) > 1e-5f) { trail += " " + noteStr(o); last = o; } }
        std::printf("  %-7s down: %s\n", RND[rm], trail.c_str());
    }
}

int main(int argc, char** argv) {
    std::string only = argc > 1 ? argv[1] : "";
    if (only == "C") { sectionC(); return 0; }
    if (only == "BHI") { sectionB(); sectionH(false); sectionH(true); sectionI(false); sectionI(true); return 0; }
    sectionA(false);
    sectionA(true);
    sectionB();
    sectionC();
    sectionD();
    sectionE();
    sectionF();
    sectionG();
    sectionH(false);
    sectionH(true);
    sectionI(false);
    sectionI(true);
    sectionJ();
    return 0;
}
