// CPU benchmark for PolyQuanta::process() with 16 channels (real module code, SDK flags).
// Build with -DCOUNT and --wrap to count core-helper calls per process() instead of timing.
#include "harness_common.hpp"
#include <random>
#include <algorithm>
#include <functional>

#ifdef COUNT
extern "C" {
static long cNearest = 0, cNext = 0, cIsAllowed = 0, cSnap = 0;
int   __real__ZN2hi3dsp18nearestAllowedStepEifRKNS0_11QuantConfigE(int, float, const hi::dsp::QuantConfig&);
int   __wrap__ZN2hi3dsp18nearestAllowedStepEifRKNS0_11QuantConfigE(int a, float b, const hi::dsp::QuantConfig& q) { ++cNearest; return __real__ZN2hi3dsp18nearestAllowedStepEifRKNS0_11QuantConfigE(a, b, q); }
int   __real__ZN2hi3dsp15nextAllowedStepEiiRKNS0_11QuantConfigE(int, int, const hi::dsp::QuantConfig&);
int   __wrap__ZN2hi3dsp15nextAllowedStepEiiRKNS0_11QuantConfigE(int a, int b, const hi::dsp::QuantConfig& q) { ++cNext; return __real__ZN2hi3dsp15nextAllowedStepEiiRKNS0_11QuantConfigE(a, b, q); }
bool  __real__ZN2hi3dsp13isAllowedStepEiRKNS0_11QuantConfigE(int, const hi::dsp::QuantConfig&);
bool  __wrap__ZN2hi3dsp13isAllowedStepEiRKNS0_11QuantConfigE(int a, const hi::dsp::QuantConfig& q) { ++cIsAllowed; return __real__ZN2hi3dsp13isAllowedStepEiRKNS0_11QuantConfigE(a, q); }
float __real__ZN2hi3dsp7snapEDOEfRKNS0_11QuantConfigEfbi(float, const hi::dsp::QuantConfig&, float, bool, int);
float __wrap__ZN2hi3dsp7snapEDOEfRKNS0_11QuantConfigEfbi(float a, const hi::dsp::QuantConfig& q, float b, bool c, int d) { ++cSnap; return __real__ZN2hi3dsp7snapEDOEfRKNS0_11QuantConfigEfbi(a, q, b, c, d); }
}
#endif

struct Scn { const char* name; int pos; int rm; int N; int maskKind; int input; bool qz; bool fix; bool slew; };
// fix: set prevUseCustomScale so the config-change detector stops firing every sample (the latch holds)
// maskKind: 0 chromatic (all on), 1 seven-note (12: major; else MOS via findBestGenerator(N,7)), 2 empty mask (none stored)
// input: 0 moving LFOs (different per channel), 1 held exact notes, 2 sequencer (new random scale note every 250 ms)

static std::vector<uint8_t> makeMask(int N, int kind) {
    if (kind == 0) return allOn(N);
    if (kind == 2) return {};
    if (N == 12) return maskFrom(12, {0,2,4,5,7,9,11});
    std::vector<uint8_t> m((size_t)N, 0); int g = hi::music::mos::findBestGenerator(N, 7);
    for (int p : hi::music::mos::generateCycle(N, g, 7)) m[(size_t)p] = 1; return m;
}

static const int SR = 48000;
static std::vector<float> makeInputs(int kind, int nS, int N, const std::vector<uint8_t>& mask) {
    std::vector<float> in((size_t)nS * 16);
    std::mt19937 rng(1234);
    std::vector<int> allowed; for (int i = 0; i < N; ++i) if (mask.empty() || mask[(size_t)i]) allowed.push_back(i);
    float held[16]; for (int c = 0; c < 16; ++c) held[c] = (allowed[(size_t)(c % allowed.size())] + N * (c / 7 - 1)) / (float)N;
    for (int s = 0; s < nS; ++s) for (int c = 0; c < 16; ++c) {
        float v;
        if (kind == 0) v = 1.2f * std::sin(2.f * 3.14159265f * (0.3f + 0.05f * c) * s / SR + 0.4f * c) + 0.1f * c - 0.8f;
        else if (kind == 1) v = held[c];
        else { if (s % (SR / 4) == 0) held[c] = (allowed[rng() % allowed.size()] + N * (int)(rng() % 3 - 1)) / (float)N; v = held[c]; }
        in[(size_t)s * 16 + c] = v;
    }
    return in;
}

static double runScn(const Scn& k, int nS, long* counts = nullptr) {
    H h; std::vector<uint8_t> mk = makeMask(k.N, k.maskKind);
    h.cfgEDO(k.N, 0, mk); h.mode(k.pos, k.rm, 5.f);
    for (int c = 0; c < 16; ++c) h.m->qzEnabled[c] = k.qz;
    if (!k.slew) h.noSlew();
    if (k.fix) h.m->quantLatch.prevUseCustomScale = true;
    std::vector<float> in = makeInputs(k.input, nS, k.N, mk);
    auto& port = h.m->inputs[PolyQuanta::IN_INPUT];
    // warm-up 0.25 s
    for (int s = 0; s < SR / 4; ++s) { for (int c = 0; c < 16; ++c) port.setVoltage(in[(size_t)(s % nS) * 16 + c], c); h.step(); }
#ifdef COUNT
    cNearest = cNext = cIsAllowed = cSnap = 0;
#endif
    auto t0 = std::chrono::steady_clock::now();
    for (int s = 0; s < nS; ++s) { for (int c = 0; c < 16; ++c) port.setVoltage(in[(size_t)s * 16 + c], c); h.step(); }
    auto t1 = std::chrono::steady_clock::now();
#ifdef COUNT
    if (counts) { counts[0] = cNearest; counts[1] = cNext; counts[2] = cIsAllowed; counts[3] = cSnap; }
#else
    (void)counts;
#endif
    return std::chrono::duration<double, std::nano>(t1 - t0).count() / nS;
}

// Input-copy-only baseline so the harness overhead can be subtracted.
static double baseline(int nS) {
    H h; auto& port = h.m->inputs[PolyQuanta::IN_INPUT]; std::vector<float> in((size_t)nS * 16, 0.1f); volatile float sink = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (int s = 0; s < nS; ++s) { for (int c = 0; c < 16; ++c) port.setVoltage(in[(size_t)s * 16 + c], c); sink = sink + port.getVoltage(3); }
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::nano>(t1 - t0).count() / nS;
}

static void micro() {
    std::printf("\n-- micro: ns per call (2M calls, random inputs within +-2 octaves) --\n");
    for (int N : {12, 31, 53, 120}) {
        std::vector<uint8_t> mk = makeMask(N, 1), ch = allOn(N);
        for (int which = 0; which < 2; ++which) {
            hi::dsp::QuantConfig qc; qc.edo = N; qc.periodOct = 1.f; qc.root = 3 % N; qc.useCustom = true;
            const std::vector<uint8_t>& m = which ? mk : ch; qc.customMaskGeneric = m.data(); qc.customMaskLen = N;
            std::mt19937 rng(7); std::uniform_real_distribution<float> U(-2.f * N, 2.f * N);
            const int K = 2000000; std::vector<float> fs((size_t)K); for (auto& f : fs) f = U(rng);
            volatile long sink = 0; volatile float fsink = 0;
            auto T = [&](const char* nm, std::function<void(float)> fn) {
                auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < K; ++i) fn(fs[(size_t)i]); auto t1 = std::chrono::steady_clock::now();
                std::printf("  N=%3d %-9s %-22s %7.1f ns\n", N, which ? "7-note" : "chromatic", nm, std::chrono::duration<double, std::nano>(t1 - t0).count() / K);
            };
            T("nearestAllowedStep", [&](float f) { sink = sink + hi::dsp::nearestAllowedStep((int)std::round(f), f, qc); });
            T("nextAllowedStep(+1)", [&](float f) { sink = sink + hi::dsp::nextAllowedStep((int)std::round(f), +1, qc); });
            T("isAllowedStep", [&](float f) { sink = sink + hi::dsp::isAllowedStep((int)std::round(f), qc); });
            T("snapEDO", [&](float f) { fsink = fsink + hi::dsp::snapEDO(f / N, qc); });
            T("snapEDO bound=true", [&](float f) { fsink = fsink + hi::dsp::snapEDO(f / N, qc, 10.f, true, 0); });
        }
    }
    {
        const int K = 2000000; std::vector<float> x((size_t)K); for (int i = 0; i < K; ++i) x[(size_t)i] = (i % 1000) / 1000.f; volatile float s = 0;
        auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < K; ++i) s = s + hi::ui::ExpTimeQuantity::knobToSec(x[(size_t)i]); auto t1 = std::chrono::steady_clock::now();
        std::printf("  knobToSec (powf)                      %7.1f ns\n", std::chrono::duration<double, std::nano>(t1 - t0).count() / K);
    }
}

int main(int argc, char** argv) {
    const int nS = (argc > 1) ? std::atoi(argv[1]) : SR * 4;
    const double budget = 1e9 / SR;
    std::vector<Scn> sc = {
        {"qz off (slew/offset only)",       1, 0, 12, 0, 0, false, false, true},
        {"Post Dir 12 chromatic LFO",       1, 0, 12, 0, 0, true,  false, true},
        {"Post Dir 12 major LFO",           1, 0, 12, 1, 0, true,  false, true},
        {"Post Near 12 major LFO",          1, 1, 12, 1, 0, true,  false, true},
        {"Pre Dir 12 major LFO",            0, 0, 12, 1, 0, true,  false, true},
        {"Post Dir 31 7-note LFO",          1, 0, 31, 1, 0, true,  false, true},
        {"Post Dir 53 7-note LFO",          1, 0, 53, 1, 0, true,  false, true},
        {"Post Dir 120 7-note LFO",         1, 0, 120, 1, 0, true, false, true},
        {"Post Near 120 7-note LFO",        1, 1, 120, 1, 0, true, false, true},
        {"Pre Dir 120 7-note LFO",          0, 0, 120, 1, 0, true, false, true},
        {"Pre Near 120 7-note LFO",         0, 1, 120, 1, 0, true, false, true},
        {"Post Dir 120 7-note held",        1, 0, 120, 1, 1, true, false, true},
        {"Post Dir 120 7-note seq",         1, 0, 120, 1, 2, true, false, true},
        {"Post Dir 120 chromatic LFO",      1, 0, 120, 0, 0, true, false, true},
        {"Post Dir 120 7-note LFO +fix",    1, 0, 120, 1, 0, true, true,  true},
        {"Pre Dir 120 7-note LFO +fix",     0, 0, 120, 1, 0, true, true,  true},
        {"Post Dir 120 7-note LFO noslew",  1, 0, 120, 1, 0, true, false, false},
        {"Post Dir 12 major held",          1, 0, 12, 1, 1, true,  false, true},
    };
#ifdef COUNT
    std::printf("%-34s %10s %10s %10s %10s   (calls per process())\n", "scenario", "nearest", "next", "isAllowed", "snapEDO");
    for (auto& k : sc) { long c[4] = {0}; runScn(k, nS, c);
        std::printf("%-34s %10.1f %10.1f %10.1f %10.1f\n", k.name, c[0] / (double)nS, c[1] / (double)nS, c[2] / (double)nS, c[3] / (double)nS); }
#else
    double base = 1e9; for (int r = 0; r < 3; ++r) base = std::min(base, baseline(nS));
    std::printf("harness input-copy overhead: %.1f ns/sample (subtracted below)\n", base);
    std::printf("%-34s %10s %10s   (min of 3 runs, %d samples each, 48 kHz budget %.0f ns)\n", "scenario", "ns/sample", "% budget", nS, budget);
    for (auto& k : sc) { double best = 1e18; for (int r = 0; r < 3; ++r) best = std::min(best, runScn(k, nS));
        best -= base; std::printf("%-34s %10.0f %9.2f%%\n", k.name, best, 100.0 * best / budget); }
    micro();
#endif
    return 0;
}
