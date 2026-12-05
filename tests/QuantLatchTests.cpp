// Unit tests for hi::dsp::QuantLatch: the config-change detector shared by the 16 channels, the
// Schmitt step, Directional Snap's direction tracker, and stickiness in cents, also in tunings
// whose period isn't an octave. The
// latch's output over whole input sequences is covered by the trajectory goldens
// (LatchTrajectoryTests.cpp).
#include "../src/core/QuantLatch.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  QuantLatch test failed: %s\n", what.c_str()); ++failures; }
}

// Latch settings for 12-EDO with the given root-relative mask, Nearest, stickiness 5 cents.
hi::dsp::LatchSettings settingsFor(const std::vector<uint8_t>* mask) {
    hi::dsp::LatchSettings s;
    s.tuningMode = 0; s.edo = 12; s.tetSteps = 9; s.tetPeriodOct = std::log2(1.5f);
    s.rootNote = 0; s.scaleIndex = 0; s.useCustomScale = true; s.customMaskGeneric = mask;
    s.quantRoundMode = 1; s.stickinessCents = 5.f;
    return s;
}

int initialisedCount(const hi::dsp::QuantLatch& latch) {
    int n = 0;
    for (int c = 0; c < 16; ++c) n += latch.ch[c].latchedInit ? 1 : 0;
    return n;
}

// Makes `calls` process() calls as the module makes them: the detector once, then each quantized
// channel. Returns the number of calls whose detector reset any latch.
int callsThatReset(hi::dsp::QuantLatch& latch, const hi::dsp::LatchSettings& s, int channels, int calls) {
    int resets = 0;
    for (int i = 0; i < calls; ++i) {
        const int before = initialisedCount(latch);
        latch.checkConfig(s);
        if (initialisedCount(latch) < before) ++resets;
        for (int c = 0; c < channels; ++c) latch.processPost(c, 0.1f * (float)c, s);
    }
    return resets;
}

// The detector resets every channel once per config change, never while the config holds.
void testConfigDetector() {
    const int CH = 4;
    const std::vector<uint8_t> major = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    hi::dsp::LatchSettings s = settingsFor(&major);
    hi::dsp::QuantLatch latch;

    callsThatReset(latch, s, CH, 1);
    check(initialisedCount(latch) == CH, "every quantized channel seeds its latch on its first call");
    check(callsThatReset(latch, s, CH, 100) == 0, "an unchanged config keeps every latch");

    // Each setting the detector compares, changed in turn (cumulatively).
    struct Change { const char* name; void (*apply)(hi::dsp::LatchSettings&); };
    const Change changes[] = {
        {"root", [](hi::dsp::LatchSettings& t) { t.rootNote = 2; }},
        {"scale index", [](hi::dsp::LatchSettings& t) { t.scaleIndex = 3; }},
        {"scale revision (mask edit)", [](hi::dsp::LatchSettings& t) { t.scaleRevision += 1; }},
        {"custom scale flag", [](hi::dsp::LatchSettings& t) { t.useCustomScale = !t.useCustomScale; }},
        {"EDO", [](hi::dsp::LatchSettings& t) { t.edo = 24; }},
        {"TET steps", [](hi::dsp::LatchSettings& t) { t.tetSteps = 13; }},
        {"TET period", [](hi::dsp::LatchSettings& t) { t.tetPeriodOct = std::log2(3.f); }},
        {"tuning mode", [](hi::dsp::LatchSettings& t) { t.tuningMode = 1; }},
    };
    for (const Change& k : changes) {
        k.apply(s);
        latch.checkConfig(s);
        check(initialisedCount(latch) == 0, std::string(k.name) + " change resets all 16 latches");
        for (int c = 0; c < CH; ++c) latch.processPost(c, 0.1f * (float)c, s);
        check(callsThatReset(latch, s, CH, 10) == 0, std::string(k.name) + " change resets the latches only once");
    }
}

// Stickiness is set in cents, so in Carlos Alpha (9 steps of a fifth, 78 cents each) 20 cents
// holds the latched step until the input is 20 cents past the 39-cent boundary, in Pre and Post.
void testStickinessFollowsPeriod() {
    const std::vector<uint8_t> all(9, 1);
    hi::dsp::LatchSettings s = settingsFor(&all);
    s.tuningMode = 1; s.tetSteps = 9; s.tetPeriodOct = std::log2(1.5f); s.stickinessCents = 20.f;
    const float boundary = 1200.f * s.tetPeriodOct / 18.f;   // midpoint of steps 0 and 1, in cents
    for (int pos = 0; pos < 2; ++pos) {
        const std::string where = pos == 0 ? "Pre" : "Post";
        hi::dsp::QuantLatch latch;
        auto stepAt = [&](float cents) {
            latch.checkConfig(s);
            const float v = cents / 1200.f;
            if (pos == 0) latch.processPre(0, v, s); else latch.processPost(0, v, s);
            return latch.ch[0].latchedStep;
        };
        check(stepAt(0.f) == 0, where + ": seeds on step 0");
        check(stepAt(boundary + 18.f) == 0, where + ": holds step 0 18 cents above the boundary");
        check(stepAt(boundary + 22.f) == 1, where + ": moves up 22 cents above the boundary");
        check(stepAt(boundary - 18.f) == 1, where + ": holds step 1 18 cents below the boundary");
        check(stepAt(boundary - 22.f) == 0, where + ": moves down 22 cents below the boundary");
    }
}

// schmittStep() in C minor pentatonic {0, 3, 5, 7, 10}, 12-EDO, stickiness 10 cents (0.1 step).
void testSchmittStep() {
    static const uint8_t pent[12] = {1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0};
    hi::dsp::QuantConfig qc;
    qc.edo = 12; qc.periodOct = 1.f; qc.root = 0; qc.useCustom = true;
    qc.customMaskGeneric = pent; qc.customMaskLen = 12;
    const float hs = hi::dsp::stickinessSteps(10.f, 12, 1.f);

    // An input wavering inside the stickiness band around the C-Eb midpoint (1.5 steps) holds
    // the latched step, from either side.
    for (int seed : {0, 3}) {
        int latched = seed;
        bool held = true;
        for (int k = 0; k < 240; ++k) {
            const double fs = 1.5 + 0.8 * hs * std::sin(k * 2.0 * 3.14159265358979 / 240.0);
            latched = hi::dsp::schmittStep(latched, fs, hs, qc);
            held = held && latched == seed;
        }
        check(held, "a wobble inside the stickiness band holds step " + std::to_string(seed));
    }

    // Past the threshold the latch moves; at the midpoint itself, with no stickiness, it holds.
    check(hi::dsp::schmittStep(0, 1.5 + 1.1 * hs, hs, qc) == 3, "past the threshold the latch moves up");
    check(hi::dsp::schmittStep(3, 1.5 - 1.1 * hs, hs, qc) == 0, "past the threshold the latch moves down");
    check(hi::dsp::schmittStep(0, 1.5, 0.f, qc) == 0 && hi::dsp::schmittStep(3, 1.5, 0.f, qc) == 3,
          "an input parked on the midpoint holds the latched step");

    // A jump lands on the nearest allowed step in one update.
    check(hi::dsp::schmittStep(0, 7.2, hs, qc) == 7, "a jump up lands on the nearest allowed step at once");
    check(hi::dsp::schmittStep(12, 2.6, hs, qc) == 3, "a jump down lands on the nearest allowed step at once");

    // A slow ramp over an octave visits every allowed step in order.
    std::vector<int> visited(1, 0);
    int latched = 0;
    for (int k = 0; k <= 1200; ++k) {
        latched = hi::dsp::schmittStep(latched, k / 100.0, hs, qc);
        if (latched != visited.back()) visited.push_back(latched);
    }
    check(visited == std::vector<int>({0, 3, 5, 7, 10, 12}), "a slow ramp visits every allowed step in order");
}

// trackDirection() in 12-EDO at 48 kHz, unless a case says otherwise.
void testDirectionTracker() {
    const double move = (double)hi::dsp::kDirectionMoveVolts * 12.0;   // steps
    const int hold = (int)(hi::dsp::kDirectionHoldSec * 48000.f);
    const float sr = 48000.f;
    hi::dsp::QuantLatch latch;

    // A ramp of 1e-5 steps per call (about 8e-7 V per sample, like a 0.01 Hz triangle of 2 Vpp)
    // keeps rising once it has moved past the movement threshold.
    double fs = 4.1;
    int wrong = 0;
    for (int i = 0; i < 20000; ++i) {
        const int d = latch.trackDirection(0, fs, 12.0, sr);
        if (i > 20 && d != +1) ++wrong;
        fs += 1e-5;
    }
    check(wrong == 0, "a very slow rise keeps its direction");

    // Steps of 0.005 steps every 64 calls, like an input updated at control rate, keep rising.
    wrong = 0;
    for (int i = 0; i < 2048; ++i) {
        if (i % 64 == 0) fs += 0.005;
        if (latch.trackDirection(0, fs, 12.0, sr) != +1) ++wrong;
    }
    check(wrong == 0, "a stepped rise keeps its direction");

    // Once the input stops, the direction lasts the hold time, then clears.
    fs += 0.005;
    latch.trackDirection(0, fs, 12.0, sr);
    int lastRising = -1;
    for (int i = 1; i <= hold + 10; ++i)
        if (latch.trackDirection(0, fs, 12.0, sr) == +1) lastRising = i;
    check(lastRising == hold, "a held input keeps its direction for the hold time, then none");

    // Moving back past the threshold reverses the direction.
    latch.trackDirection(0, fs + 0.01, 12.0, sr);
    check(latch.trackDirection(0, fs + 0.01 - 2.0 * move, 12.0, sr) == -1, "moving back reverses the direction");

    // A change of more than half a step in one call is a jump and clears the direction; a smaller
    // one is travel.
    check(latch.trackDirection(0, fs + 0.4, 12.0, sr) == +1, "a change of 0.4 steps is travel");
    check(latch.trackDirection(0, fs + 1.4, 12.0, sr) == 0, "a change of one step is a jump");

    // In 5-EDO, whose step is 240 cents, the jump size is capped at 50 cents: a semitone keypress
    // (0.42 steps) is a jump, and 24 cents (0.1 steps) in one call is still travel.
    {
        hi::dsp::QuantLatch coarse;
        const double held = 2.0;
        for (int i = 0; i < 100; ++i) coarse.trackDirection(0, held, 5.0, sr);
        check(coarse.trackDirection(0, held + 5.0 / 12.0, 5.0, sr) == 0, "5-EDO: a semitone keypress is a jump");
        check(coarse.trackDirection(0, held + 5.0 / 12.0 + 0.1, 5.0, sr) == +1, "5-EDO: 24 cents in one call is travel");
    }

    // The direction restarts when the tuning changes and when the channel is released: the next
    // call returns no direction and anchors at the input.
    {
        hi::dsp::QuantLatch r;
        hi::dsp::LatchSettings s;
        s.edo = 12;
        r.checkConfig(s);
        double x = 4.0;
        for (int i = 0; i < 100; ++i) { r.trackDirection(0, x, 12.0, sr); x += 1e-3; }
        check(r.trackDirection(0, x, 12.0, sr) == +1, "restart: the input is rising before the change");
        s.edo = 19;
        r.checkConfig(s);
        x += 1e-3;
        check(r.trackDirection(0, x, 12.0, sr) == 0, "a changed tuning restarts the direction");
        check(r.trackDirection(0, x - 2.0 * move, 12.0, sr) == -1, "a changed tuning re-anchors the direction at the input");

        for (int i = 0; i < 100; ++i) { x += 1e-3; r.trackDirection(0, x, 12.0, sr); }
        check(r.trackDirection(0, x + 1e-3, 12.0, sr) == +1, "restart: the input is rising before the release");
        r.release(0);
        x += 2e-3;
        check(r.trackDirection(0, x, 12.0, sr) == 0, "a released channel restarts its direction");
        check(r.trackDirection(0, x - 2.0 * move, 12.0, sr) == -1, "a released channel re-anchors the direction at the input");
    }

    // Fast LFOs keep their direction: a 10 Vpp triangle at 50 Hz in 5- and 12-EDO and at 5 Hz in
    // 120-EDO, each moving half the jump size per sample.
    struct Lfo { int N; double hz; };
    for (const Lfo& l : {Lfo{5, 50.0}, Lfo{12, 50.0}, Lfo{120, 5.0}}) {
        hi::dsp::QuantLatch fast;
        const int period = (int)(48000.0 / l.hz);
        int mismatches = 0;
        for (int i = 0; i < 4 * period; ++i) {
            const int p = i % period;
            const double v = (p < period / 2) ? -5.0 + 20.0 * p / period : 5.0 - 20.0 * (p - period / 2) / period;
            const int want = (p < period / 2) ? +1 : -1;
            const int d = fast.trackDirection(0, v * l.N, (double)l.N, sr);
            if (i > 0 && p != 0 && p != period / 2 && d != want) ++mismatches;
        }
        check(mismatches == 0, std::to_string(l.N) + "-EDO: a fast LFO keeps its direction");
    }
}

// The stickiness cap is 20 cents, or 40% of a step when that is smaller.
void testStickinessCap() {
    check(hi::dsp::stickinessCapCents(12, 1.f) == 20.f, "12-EDO cap is 20 cents");
    check(hi::dsp::stickinessCapCents(5, 1.f) == 20.f, "5-EDO cap is 20 cents");
    check(std::fabs(hi::dsp::stickinessCapCents(120, 1.f) - 4.f) < 1e-4f, "120-EDO cap is 40% of 10 cents");
    check(std::fabs(hi::dsp::stickinessCapCents(53, 1.f) - 480.f / 53.f) < 1e-4f, "53-EDO cap is 40% of a step");
    check(hi::dsp::stickinessCapCents(9, std::log2(1.5f)) == 20.f, "Carlos Alpha cap is 20 cents");
}

} // namespace

namespace pqtests {

// Returns 0 when every QuantLatch unit test passes.
int run_quant_latch_tests() {
    testConfigDetector();
    testSchmittStep();
    testDirectionTracker();
    testStickinessFollowsPeriod();
    testStickinessCap();
    if (failures) std::fprintf(stderr, "QuantLatch tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
