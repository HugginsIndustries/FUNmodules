// Unit tests for hi::dsp::glide::Slew, the per-channel slew stage, the slew-time knob taper and the
// shape rate multiplier: knobs at 0 don't glide, a glide lands on its target in both signal chains,
// and a glide turned on starts from the current value. How process() wires the stage is pinned by
// the slew goldens, tests/golden/slew_goldens.txt.
#include "../src/core/Slew.hpp"
#include "../src/core/QuantLatch.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Slew test failed: %s\n", what.c_str()); ++failures; }
}

const float kDt = 1.f / 48000.f;

// Runs the slew toward target for n samples with the given time and no shape; returns the last value.
float run(hi::dsp::glide::Slew& s, float target, float sec, int n) {
    float y = 0.f;
    for (int i = 0; i < n; ++i) y = s.process(target, sec, 1.f, 1.f, kDt);
    return y;
}

// A knob at 0 is no glide, and the taper above it runs from MIN_SEC to MAX_SEC.
void testKnobTaper() {
    using namespace hi::dsp::glide;
    check(knobToSec(0.f) == 0.f, "a knob at 0 is 0 s");
    check(knobToSec(1.f) == hi::consts::MAX_SEC, "a knob at 1 is MAX_SEC");
    check(std::fabs(knobToSec(0.2f) - 1e-3f) < 1e-6f, "a knob at 0.2 is 1 ms");
    check(knobToSec(1e-3f) >= hi::consts::MIN_SEC, "a knob just above 0 is at least MIN_SEC");
    check(secToKnob(0.f) == 0.f, "0 s is a knob at 0");
    check(std::fabs(secToKnob(knobToSec(0.6f)) - 0.6f) < 1e-5f, "secToKnob inverts knobToSec");
}

// A cached knob time equals knobToSec() for every knob position, as the knob moves and when it stops.
void testKnobTimeCache() {
    hi::dsp::glide::KnobTime cached;
    bool same = true;
    for (int i = 0; i <= 1000; ++i) {
        const float knob = (float)((i * 37) % 1001) / 1000.f;      // jumps around the range
        same = same && cached.get(knob) == hi::dsp::glide::knobToSec(knob) && cached.get(knob) == hi::dsp::glide::knobToSec(knob);
    }
    check(same, "a cached knob time equals knobToSec at every position, moved or held");
    check(hi::dsp::glide::KnobTime().get(0.f) == 0.f, "a fresh cache gives 0 s for a knob at 0");
}

// With the channel knob and the global slew add both at 0, as process() sums them, a step lands
// on its target on its first sample; either knob above 0 glides.
void testKnobsAtZero() {
    using namespace hi::dsp::glide;
    Slew s;
    s.reset(0.f);
    check(s.process(1.f, knobToSec(0.f) + knobToSec(0.f), 1.f, 1.f, kDt) == 1.f,
          "with every slew knob at 0 a 0 -> 1 V step lands on the first sample");
    check(s.process(-0.25f, knobToSec(0.f) + knobToSec(0.f), 1.f, 1.f, kDt) == -0.25f,
          "with every slew knob at 0 a step down lands on the first sample");

    Slew a; a.reset(0.f);
    check(a.process(1.f, knobToSec(0.2f) + knobToSec(0.f), 1.f, 1.f, kDt) < 1.f, "the channel knob above 0 glides");
    Slew b; b.reset(0.f);
    check(b.process(1.f, knobToSec(0.f) + knobToSec(0.2f), 1.f, 1.f, kDt) < 1.f, "the slew add knob above 0 glides");
}

// Each sample moves the distance left times dt / sec, scaled by the rise multiplier going up and
// the fall multiplier going down: an exponential approach.
void testExponentialStep() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    const float sec = 0.01f;
    const double k = (double)kDt / sec;
    check(std::fabs(s.process(1.f, sec, 1.f, 1.f, kDt) - (float)k) < 1e-7f, "one sample up moves dt / sec of the distance");
    const double left = 1.0 - k;
    check(std::fabs(s.process(1.f, sec, 1.f, 1.f, kDt) - (float)(1.0 - left * (1.0 - k))) < 1e-7f,
          "the next sample moves dt / sec of what is left");

    hi::dsp::glide::Slew up; up.reset(0.f);
    check(std::fabs(up.process(1.f, sec, 2.f, 0.5f, kDt) - (float)(2.0 * k)) < 1e-7f, "going up uses the rise multiplier");
    hi::dsp::glide::Slew down; down.reset(1.f);
    check(std::fabs(down.process(0.f, sec, 2.f, 0.5f, kDt) - (float)(1.0 - 0.5 * k)) < 1e-7f, "going down uses the fall multiplier");
    hi::dsp::glide::Slew fast; fast.reset(0.f);
    check(fast.process(1.f, sec, 1000.f, 1.f, kDt) == 1.f, "a step longer than the distance lands on the target, not past it");
}

// The shape knobs scale the glide's rate: 1 at 0, (e^8 - 1) / 8 at Log 100%, 4/7 at Exp 100%, and
// falling steadily from Log to Exp.
void testShapeRateMul() {
    using hi::dsp::glide::shapeRateMul;
    check(shapeRateMul(0.f) == 1.f, "a shape of 0 leaves the rate alone");
    check(std::fabs(shapeRateMul(-1.f) - (float)((std::exp(8.0) - 1.0) / 8.0)) < 1e-3f, "Log 100% multiplies the rate by (e^8 - 1) / 8");
    check(std::fabs(shapeRateMul(1.f) - 4.f / 7.f) < 1e-6f, "Exp 100% multiplies the rate by 4/7");
    bool falling = true;
    for (int i = -100; i < 100; ++i) falling = falling && shapeRateMul((i + 1) / 100.f) < shapeRateMul(i / 100.f);
    check(falling, "the multiplier falls from Log to Exp");
}

// In Post the slew feeds the quantizer latch, as process() does: after a jump from C4 to a held
// A3 in C major with a 50 ms slew, the slew lands on A3 itself, so a strength below 100% plays A3
// too. A 10 s glide to a held 7 V lands on it as well.
void testPostLandsOnHeldNote() {
    const std::vector<uint8_t> major = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    const hi::dsp::TuningTable table = hi::dsp::tableForSettings(0, 12, 9, 0.f, 0, true, major);
    hi::dsp::LatchSettings ls;
    ls.table = &table;
    ls.quantRoundMode = 1; ls.stickinessCents = 5.f;
    hi::dsp::QuantLatch latch;
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    float slewed = 0.f, quantized = 0.f;
    for (int i = 0; i < 48000; ++i) {                          // 1 s on C4
        latch.beginCall(ls);
        slewed = s.process(0.f, 0.05f, 1.f, 1.f, kDt);
        quantized = latch.processPost(0, slewed);
    }
    for (int i = 0; i < 2 * 48000; ++i) {                      // 2 s on A3
        latch.beginCall(ls);
        slewed = s.process(-0.25f, 0.05f, 1.f, 1.f, kDt);
        quantized = latch.processPost(0, slewed);
    }
    check(quantized == -0.25f, "Post plays the held A3");
    check(slewed == -0.25f, "in Post the slew lands on the held A3");
    const float half = slewed + (quantized - slewed) * 0.5f;
    check(half == -0.25f, "in Post a 50% strength plays the held A3");

    hi::dsp::glide::Slew longGlide;
    longGlide.reset(6.f);
    check(run(longGlide, 7.f, 10.f, 200 * 48000) == 7.f, "a 10 s glide from 6 V lands on a held 7 V");
}

// While a channel doesn't glide, its slew follows the target, so turning the glide on with the
// target held keeps the output where it is.
void testOffThenOnKeepsValue() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    run(s, 2.f, 0.f, 100);                                     // slew off, holding 2 V
    check(s.process(2.f, 0.1f, 1.f, 1.f, kDt) == 2.f, "turning the glide on with the target held keeps the output");
    check(s.process(2.5f, 0.1f, 1.f, 1.f, kDt) > 2.f, "the glide then starts from the held value");
}

} // namespace

namespace pqtests {

// Returns 0 when every slew test passes.
int run_slew_tests() {
    testKnobTaper();
    testKnobTimeCache();
    testKnobsAtZero();
    testExponentialStep();
    testShapeRateMul();
    testPostLandsOnHeldNote();
    testOffThenOnKeepsValue();
    if (failures) std::fprintf(stderr, "Slew tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
