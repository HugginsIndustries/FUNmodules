// CPU benchmark for PolyQuanta::process() with its 8 channels (real module code, SDK flags), from one poly cable in
// POLY IN, a few rows with every MOD input patched, and a few rows again from 8 mono cables in IN 1-8.
// Build with -DCOUNT and --wrap to count core-helper calls per process() instead of timing.
#include "harness_common.hpp"
#include "../TuningLookups.hpp"
#include "../../src/core/MosScales.hpp"
#include <random>
#include <algorithm>
#include <functional>

#ifdef COUNT
extern "C" {
static long cNearest = 0;
hi::dsp::TableNote __real__ZN2hi3dsp18nearestAllowedNoteEfRKNS0_11TuningTableE(float, const hi::dsp::TuningTable&);
hi::dsp::TableNote __wrap__ZN2hi3dsp18nearestAllowedNoteEfRKNS0_11TuningTableE(float v, const hi::dsp::TuningTable& t) { ++cNearest; return __real__ZN2hi3dsp18nearestAllowedNoteEfRKNS0_11TuningTableE(v, t); }
}
#endif

struct Scn { const char* name; int pos; int rm; int N; int maskKind; int input; float strength; bool setTimes; const char* unequal; bool offsets; float slewSec; float riseCurve; float fallCurve; };
// A setting a scenario changes before its warm-up, beyond what Scn sets, or nullptr.
typedef void (*Setup)(PolyQuanta&);
static const int kCh = PolyQuanta::kChannels;
typedef hi::dsp::ChannelKnob K;
// Knob k of every channel's block set to v.
static void setKnobs(PolyQuanta& m, int k, float v) { for (int c = 0; c < kCh; ++c) m.params[(size_t)PolyQuanta::blockParam(c, k)].setValue(v); }
// A channel's Every note or Constant time, for the rise and the fall alike.
static void bothWays(bool (&option)[hi::dsp::kSlewDirections], bool on) { option[hi::dsp::kRise] = option[hi::dsp::kFall] = on; }
static void vibratoOn(PolyQuanta& m) { setKnobs(m, K::Rate, hi::dsp::rateHzTurn(5.f)); }
// The vibrato at 5 Hz with every shape knob off its default: a triangle with a 30% climb, half a depth above the note,
// a 0.5 s swell and 20% drift
static void vibratoShaped(PolyQuanta& m) {
    vibratoOn(m);
    setKnobs(m, K::Offset, 0.5f); setKnobs(m, K::Swell, 0.5f); setKnobs(m, K::Wave, 1.f); setKnobs(m, K::Width, 0.3f);
    setKnobs(m, K::Drift, 0.2f);
}
// The vibrato at 5 Hz with every channel's DEPTH at 1 step of the scale (Depth in steps, Steps stay in scale), whose
// cents the engine works out again at each of the LFOs' note changes
static void vibratoInSteps(PolyQuanta& m) {
    vibratoOn(m);
    setKnobs(m, K::Depth, hi::dsp::depthStepsTurn(1.f));
    for (hi::dsp::ChannelSettings& c : m.settings.channels) c.depthInSteps = c.stepsInScale = true;
}
static void everyNoteOn(PolyQuanta& m) { for (hi::dsp::ChannelSettings& c : m.settings.channels) bothWays(c.everyNote, true); }
static void constantTimeOn(PolyQuanta& m) { for (hi::dsp::ChannelSettings& c : m.settings.channels) bothWays(c.constantTime, true); }
static void bothSlewOptionsOn(PolyQuanta& m) { everyNoteOn(m); constantTimeOn(m); }
// maskKind: 0 chromatic (all on), 1 seven-note (12: major; else MOS via findBestGenerator(N,7)), 2 empty mask (none stored)
// input: 0 moving LFOs (different per channel), 1 held exact notes, 2 sequencer (new random scale note every 250 ms),
// 3 fast sequencer (new random scale note every 5 ms, each raising its channel's CHANGE gate)
// strength: every channel's quantize strength, 0 skipping the quantizer
// unequal: the built-in unequal tuning of N notes to play instead of N-EDO, or none; offsets: every channel's STEP
// knob at 1 to 4 steps up or down
// setTimes: every channel's TIME knobs set to slewSec, an octave's time, 0.2 ms when left out, rather than left at 0;
// riseCurve and fallCurve: every channel's rise and fall CURVE knobs, 0 when left out

static std::vector<uint8_t> makeMask(int N, int kind) {
    if (kind == 0) return allOn(N);
    if (kind == 2) return {};
    if (N == 12) return maskFrom(12, {0,2,4,5,7,9,11});
    // The first 7 notes of the generator's chain from the root, or all its notes when it has fewer
    std::vector<uint8_t> m((size_t)N, 0); const int g = hi::music::mos::findBestGenerator(N, 7);
    for (int k = 0, p = 0; k < 7 && !m[(size_t)p]; ++k, p = (p + g) % N) m[(size_t)p] = 1;
    return m;
}

static const int SR = 48000;
static std::vector<float> makeInputs(int kind, int nS, int N, const std::vector<uint8_t>& mask) {
    std::vector<float> in((size_t)nS * kCh);
    std::mt19937 rng(1234);
    std::vector<int> allowed; for (int i = 0; i < N; ++i) if (mask.empty() || mask[(size_t)i]) allowed.push_back(i);
    float held[kCh]; for (int c = 0; c < kCh; ++c) held[c] = (allowed[(size_t)(c % allowed.size())] + N * (c / 7 - 1)) / (float)N;
    for (int s = 0; s < nS; ++s) for (int c = 0; c < kCh; ++c) {
        float v;
        if (kind == 0) v = 1.2f * std::sin(2.f * 3.14159265f * (0.3f + 0.05f * c) * s / SR + 0.4f * c) + 0.1f * c - 0.8f;
        else if (kind == 1) v = held[c];
        else {
            const int every = (kind == 2) ? SR / 4 : SR / 200;
            if (s % every == 0) held[c] = (allowed[rng() % allowed.size()] + N * (int)(rng() % 3 - 1)) / (float)N;
            v = held[c];
        }
        in[(size_t)s * kCh + c] = v;
    }
    return in;
}

// Where a row's inputs go: every channel through POLY IN, or each channel's own IN from a mono cable.
enum Feed { kPolyIn, kOwnIns };

// Writes sample s of `in` to the jacks `feed` names.
static void feedSample(PolyQuanta& m, Feed feed, const std::vector<float>& in, int s) {
    if (feed == kPolyIn) { auto& port = m.inputs[PolyQuanta::POLY_INPUT]; for (int c = 0; c < kCh; ++c) port.setVoltage(in[(size_t)s * kCh + c], c); }
    else for (int c = 0; c < kCh; ++c) m.inputs[PolyQuanta::CH_INPUT + c].setVoltage(in[(size_t)s * kCh + c]);
}

// Every MOD input, MOD 1-8 and MOD ALL, patched with a 16-channel cable, one channel for each knob of a block.
static const int kModPorts = kCh + 1;
static const int kModChannels = 16;
static rack::engine::Input& modPort(PolyQuanta& m, int i) {
    return m.inputs[i < kCh ? (int)PolyQuanta::MOD_INPUT + i : (int)PolyQuanta::MOD_ALL_INPUT];
}
static void patchMods(PolyQuanta& m) { for (int i = 0; i < kModPorts; ++i) modPort(m, i).channels = kModChannels; }
// Writes sample s's CV to every MOD input's 16 channels: a fixed voltage of its own, -0.3 to 0.3 V, plus a 0.7 Hz sine
// of 0.2 V that they share, so every knob of every channel moves on every sample by a few percent of its travel.
static void feedMods(PolyQuanta& m, int s) {
    const float lfo = 0.2f * std::sin(2.f * 3.14159265f * 0.7f * s / 48000.f);
    for (int i = 0; i < kModPorts; ++i) {
        float* v = modPort(m, i).getVoltages();
        for (int k = 0; k < kModChannels; ++k) v[k] = 0.1f * (float)((i + k) % 7 - 3) + lfo;
    }
}

// `mods`: every MOD input patched, with CV that moves every knob on every sample (feedMods).
static double runScn(const Scn& k, int nS, long* counts = nullptr, Setup setup = nullptr, Feed feed = kPolyIn, bool mods = false) {
    H h(feed == kPolyIn ? kCh : 0); std::vector<uint8_t> mk = makeMask(k.N, k.maskKind);
    if (mods) patchMods(*h.m);
    if (feed == kOwnIns) for (int c = 0; c < kCh; ++c) h.plugIn(c);
    // Constant time off, so a row's slew is the follower unless its setup turns Constant time on
    for (hi::dsp::ChannelSettings& c : h.m->settings.channels) bothWays(c.constantTime, false);
    if (k.unequal) setTuning(*h.m, [&](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningUnequal; t.unequal = pqtests::builtIn(k.unequal); t.rootNote = 0; t.mask = mk;
    });
    else h.cfgEDO(k.N, 0, mk);
    h.mode(k.pos, k.rm, 5.f);
    const float notesPerPeriod = (float)h.m->tuning.latest().size();
    if (k.offsets) for (int c = 0; c < kCh; ++c)
        h.knob(c, K::Step, (c % 2 ? -1.f : 1.f) * (float)(1 + c % 4) / notesPerPeriod);
    setKnobs(*h.m, K::Strength, k.strength);
    // Each channel's TIME knobs at the row's slew time, or 0.2 ms an octave, which every knob at 0 gave before a knob
    // at 0 meant no slew, so builds from before and after that do the same work.
    if (k.setTimes) {
        const float knob = hi::dsp::glide::secToKnob(k.slewSec > 0.f ? k.slewSec : 2e-4f);
        setKnobs(*h.m, K::RiseTime, knob); setKnobs(*h.m, K::FallTime, knob);
    }
    else h.noSlew();
    setKnobs(*h.m, K::RiseCurve, k.riseCurve); setKnobs(*h.m, K::FallCurve, k.fallCurve);
    if (setup) setup(*h.m);
    std::vector<float> in = makeInputs(k.input, nS, k.N, mk);
    // warm-up 0.25 s
    for (int s = 0; s < SR / 4; ++s) { feedSample(*h.m, feed, in, s % nS); if (mods) feedMods(*h.m, s); h.step(); }
#ifdef COUNT
    cNearest = 0;
#endif
    auto t0 = std::chrono::steady_clock::now();
    for (int s = 0; s < nS; ++s) { feedSample(*h.m, feed, in, s); if (mods) feedMods(*h.m, s); h.step(); }
    auto t1 = std::chrono::steady_clock::now();
#ifdef COUNT
    if (counts) counts[0] = cNearest;
#else
    (void)counts;
#endif
    return std::chrono::duration<double, std::nano>(t1 - t0).count() / nS;
}

// Input-copy-only baseline for `feed` so the harness overhead can be subtracted.
static double baseline(int nS, Feed feed) {
    H h; std::vector<float> in((size_t)nS * kCh, 0.1f); volatile float sink = 0;
    auto t0 = std::chrono::steady_clock::now();
    rack::engine::Input& read = h.m->inputs[feed == kPolyIn ? (int)PolyQuanta::POLY_INPUT : (int)PolyQuanta::CH_INPUT + 3];
    const int voice = feed == kPolyIn ? 3 : 0;
    for (int s = 0; s < nS; ++s) { feedSample(*h.m, feed, in, s); sink = sink + read.getVoltage(voice); }
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::nano>(t1 - t0).count() / nS;
}

// The MOD inputs' CV-writing overhead alone (feedMods), subtracted from the MOD rows on top of POLY IN's.
static double modBaseline(int nS) {
    H h; patchMods(*h.m); volatile float sink = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (int s = 0; s < nS; ++s) { feedMods(*h.m, s); sink = sink + h.m->inputs[PolyQuanta::MOD_ALL_INPUT].getVoltage(3); }
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::nano>(t1 - t0).count() / nS;
}

static void micro() {
    std::printf("\n-- micro: ns per call (2M calls, random inputs within +-2 octaves) --\n");
    for (int N : {12, 31, 53, 120}) {
        std::vector<uint8_t> mk = makeMask(N, 1), ch = allOn(N);
        for (int which = 0; which < 2; ++which) {
            const std::vector<uint8_t>& m = which ? mk : ch;
            const hi::dsp::TuningTable table = hi::dsp::makeEqualTable(N, 1200.0, m.data(), N, 3 % N);
            std::mt19937 rng(7); std::uniform_real_distribution<float> U(-2.f * N, 2.f * N);
            const int K = 2000000; std::vector<float> fs((size_t)K); for (auto& f : fs) f = U(rng);
            volatile long sink = 0;
            auto T = [&](const char* nm, std::function<void(float)> fn) {
                auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < K; ++i) fn(fs[(size_t)i]); auto t1 = std::chrono::steady_clock::now();
                std::printf("  N=%3d %-9s %-22s %7.1f ns\n", N, which ? "7-note" : "chromatic", nm, std::chrono::duration<double, std::nano>(t1 - t0).count() / K);
            };
            T("nearestAllowedNote", [&](float f) { sink = sink + hi::dsp::nearestAllowedNote(f / N, table).entry; });
        }
    }
    {
        const int K = 2000000; std::vector<float> x((size_t)K); for (int i = 0; i < K; ++i) x[(size_t)i] = (i % 1000) / 1000.f; volatile float s = 0;
        auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < K; ++i) s = s + hi::dsp::glide::knobToSec(x[(size_t)i]); auto t1 = std::chrono::steady_clock::now();
        std::printf("  knobToSec (powf)                      %7.1f ns\n", std::chrono::duration<double, std::nano>(t1 - t0).count() / K);
    }
}

int main(int argc, char** argv) {
    const int nS = (argc > 1) ? std::atoi(argv[1]) : SR * 4;
    const double budget = 1e9 / SR;
    std::vector<Scn> sc = {
        {"strength 0% (slew/offset only)",  1, 0, 12, 0, 0, 0.f, true},
        {"Post Dir 12 chromatic LFO",       1, 0, 12, 0, 0, 1.f, true},
        {"Post Dir 12 major LFO",           1, 0, 12, 1, 0, 1.f, true},
        {"Post Near 12 major LFO",          1, 1, 12, 1, 0, 1.f, true},
        {"Pre Dir 12 major LFO",            0, 0, 12, 1, 0, 1.f, true},
        {"Post Dir 31 7-note LFO",          1, 0, 31, 1, 0, 1.f, true},
        {"Post Dir 53 7-note LFO",          1, 0, 53, 1, 0, 1.f, true},
        {"Post Dir 120 7-note LFO",         1, 0, 120, 1, 0, 1.f, true},
        {"Post Near 120 7-note LFO",        1, 1, 120, 1, 0, 1.f, true},
        {"Pre Dir 120 7-note LFO",          0, 0, 120, 1, 0, 1.f, true},
        {"Pre Near 120 7-note LFO",         0, 1, 120, 1, 0, 1.f, true},
        {"Post Dir 120 7-note held",        1, 0, 120, 1, 1, 1.f, true},
        {"Post Dir 120 7-note seq",         1, 0, 120, 1, 2, 1.f, true},
        {"Post Dir 120 chromatic LFO",      1, 0, 120, 0, 0, 1.f, true},
        {"Post Dir 120 7-note LFO noslew",  1, 0, 120, 1, 0, 1.f, false},
        {"Post Dir 12 major held",          1, 0, 12, 1, 1, 1.f, true},
        {"Post Dir 5-limit major LFO offsets", 1, 0, 12, 1, 0, 1.f, true, "5-limit just", true},
        // Every channel moving most of the time, at 200 ms an octave: the shapes at ±0.5, and fully left, the costliest
        {"Post Dir 12 major seq slew +-0.5", 1, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, 0.5f, -0.5f},
        {"Post Dir 12 major seq slew -1",    1, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, -1.f, -1.f},
        // A note change on every channel every 5 ms, each starting a gate on its CHANGE jack and CHANGES
        {"Post Dir 12 major fast seq",       1, 0, 12, 1, 3, 1.f, true},
    };
    // Scenarios with a setting the rows above leave at its default
    struct SetScn { Scn scn; Setup setup; };
    std::vector<SetScn> setSc = {
        {{"Post Dir 12 major LFO vibrato",   1, 0, 12, 1, 0, 1.f, true}, vibratoOn},
        {{"Pre Dir 12 major LFO vibrato",    0, 0, 12, 1, 0, 1.f, true}, vibratoOn},
        {{"Post Dir 12 major LFO vib. shaped", 1, 0, 12, 1, 0, 1.f, true}, vibratoShaped},
        {{"Post Dir 12 major LFO vib. steps", 1, 0, 12, 1, 0, 1.f, true}, vibratoInSteps},
        // A new module's slew, Constant time on, with the LFOs, which move slower than its jump and pass straight through
        {{"Post Dir 12 major LFO constant",      1, 0, 12, 1, 0, 1.f, true}, constantTimeOn},
        // The slew options, every channel gliding most of the time as in the shaped rows above
        {{"Post Dir 12 major seq +-0.5 every note", 1, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, 0.5f, -0.5f}, everyNoteOn},
        {{"Post Dir 12 major seq +-0.5 constant",   1, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, 0.5f, -0.5f}, constantTimeOn},
        {{"Pre Dir 12 major seq +-0.5 constant",    0, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, 0.5f, -0.5f}, constantTimeOn},
        {{"Post Dir 12 major seq +-0.5 both",       1, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, 0.5f, -0.5f}, bothSlewOptionsOn},
    };
    // Every MOD input patched, its CV moving every knob of every channel on every sample, so each channel's TIME, RATE
    // and CURVE knobs are worked out again on every sample: with the vibrato, and with Constant time gliding most of the
    // time on curves, so its glides' times and curves move mid-glide
    std::vector<SetScn> modSc = {
        {{"Post Dir 12 major LFO vibrato MOD",  1, 0, 12, 1, 0, 1.f, true}, vibratoOn},
        {{"Post Dir 12 major seq +-0.5 constant MOD", 1, 0, 12, 1, 2, 1.f, true, nullptr, false, 0.2f, 0.5f, -0.5f}, constantTimeOn},
    };
    // A few rows again from 8 mono cables in IN 1-8, which process() routes as the module does (routeChannelInputs)
    std::vector<Scn> ownSc = {
        {"strength 0% (slew/offset only)",  1, 0, 12, 0, 0, 0.f, true},
        {"Post Dir 12 major LFO",           1, 0, 12, 1, 0, 1.f, true},
        {"Pre Dir 12 major LFO",            0, 0, 12, 1, 0, 1.f, true},
        {"Post Dir 120 7-note LFO",         1, 0, 120, 1, 0, 1.f, true},
    };
#ifdef COUNT
    std::printf("%-34s %10s   (calls per process())\n", "scenario", "nearest");
    auto row = [&](const Scn& k, Setup setup, Feed feed, bool mods) { long c[1] = {0}; runScn(k, nS, c, setup, feed, mods);
        std::printf("%-34s %10.2f\n", k.name, c[0] / (double)nS); };
    auto heading = [](Feed) {};
#else
    double base[2] = {1e9, 1e9}, modBase = 1e9;
    for (Feed feed : {kPolyIn, kOwnIns}) for (int r = 0; r < 3; ++r) base[feed] = std::min(base[feed], baseline(nS, feed));
    for (int r = 0; r < 3; ++r) modBase = std::min(modBase, modBaseline(nS));
    std::printf("%-34s %10s %10s   (min of 3 runs, %d samples each, 48 kHz budget %.0f ns)\n", "scenario", "ns/sample", "% budget", nS, budget);
    auto heading = [&](Feed feed) {
        std::printf("-- %s: harness input-copy overhead %.1f ns/sample, subtracted below --\n",
                    feed == kPolyIn ? "8 channels in POLY IN" : "8 mono cables in IN 1-8", base[feed]);
    };
    auto row = [&](const Scn& k, Setup setup, Feed feed, bool mods) { double best = 1e18; for (int r = 0; r < 3; ++r) best = std::min(best, runScn(k, nS, nullptr, setup, feed, mods));
        best -= base[feed] + (mods ? modBase : 0.0); std::printf("%-34s %10.0f %9.2f%%\n", k.name, best, 100.0 * best / budget); };
#endif
    heading(kPolyIn);
    for (auto& k : sc) row(k, nullptr, kPolyIn, false);
    for (auto& e : setSc) row(e.scn, e.setup, kPolyIn, false);
#ifndef COUNT
    std::printf("-- every MOD input patched: harness CV-writing overhead %.1f ns/sample, also subtracted below --\n", modBase);
#endif
    for (auto& e : modSc) row(e.scn, e.setup, kPolyIn, true);
    heading(kOwnIns);
    for (auto& k : ownSc) row(k, nullptr, kOwnIns, false);
#ifndef COUNT
    micro();
#endif
    return 0;
}
