// Unit tests for hi::dsp::glide::Slew, the per-channel slew stage, the shape knobs' powers and the slew-time knob taper:
// knobs at 0 don't glide; the slew follows its target by Bogaudio's shaped law, so an octave takes the slew's time at
// every shape and a smaller move less; the shapes start fast or slow; a ramp slower than the slew passes through and a
// faster one is rate-limited; knobs that move mid-move, a reversal and slew off then on; a glide lands on its target
// in both signal chains. Constant time's curves and glides: every move takes the slew's time, a jump starts a new
// glide, slower movement passes through, a glide keeps its curve, and switching it on or off mid-move never jumps. How
// process() wires the stage is pinned by the slew goldens, tests/golden/slew_goldens.txt.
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

// Runs the slew toward target for n samples with the given time and power, rising and falling; returns the last value.
float run(hi::dsp::glide::Slew& s, float target, float sec, int n, float power = 1.f) {
    float y = 0.f;
    for (int i = 0; i < n; ++i) y = s.process(target, sec, power, power, kDt);
    return y;
}

// Whether the slew's value, a double, is on target. Fully left a move's end is so flat that the float the slew returns
// reaches a non-zero target 14-23% of the move's time early, depending on the target, and the value lands with it; a
// move to 0 V keeps its last tiny distances, so the timing tests time moves that end on 0 V.
bool landed(const hi::dsp::glide::Slew& s, float target) { return s.out == (double)target; }

// Moves a slew settled at from to target and counts the samples until it lands, up to limit; -1 if it doesn't.
int samplesToLand(float from, float target, float sec, float power, int limit = 1000000) {
    hi::dsp::glide::Slew s;
    s.reset(from);
    for (int i = 1; i <= limit; ++i) {
        s.process(target, sec, power, power, kDt);
        if (landed(s, target)) return i;
    }
    return -1;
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

// The shape knobs' powers, as Bogaudio maps its shapes: 0.1 fully left, 1 at 0 and 2 fully right, rising between.
void testShapePower() {
    using hi::dsp::glide::shapePower;
    check(std::fabs(shapePower(-1.f) - 0.1f) < 1e-6f, "a shape fully left is a power of 0.1");
    check(shapePower(0.f) == 1.f, "a shape of 0 is a power of 1");
    check(shapePower(1.f) == 2.f, "a shape fully right is a power of 2");
    check(std::fabs(shapePower(-0.5f) - 0.55f) < 1e-6f && std::fabs(shapePower(0.5f) - 1.5f) < 1e-6f, "halfway each way is halfway in power");
    bool rising = true;
    for (int i = -100; i < 100; ++i) rising = rising && shapePower((i + 1) / 100.f) > shapePower(i / 100.f);
    check(rising, "the power rises from fully left to fully right");
}

// An octave takes the slew's time at every shape, within a sample of 4,800 for 100 ms, up or down, and a fifth takes
// the time times (7/12) to the power: less than an octave at every shape. Each move lands on 0 V, where the last tiny
// distances fully left stay above a double's resolution, so the end shows exactly when it comes.
void testOctaveAndFifthTimes() {
    using hi::dsp::glide::shapePower;
    for (float shape : {-1.f, 0.f, 1.f}) {
        const float power = shapePower(shape);
        const std::string at = " at a shape of " + std::to_string((int)shape);
        const int octaveUp = samplesToLand(-1.f, 0.f, 0.1f, power), octaveDown = samplesToLand(1.f, 0.f, 0.1f, power);
        check(octaveUp >= 4800 && octaveUp <= 4801, "an octave up lands at the slew's time" + at);
        check(octaveDown >= 4800 && octaveDown <= 4801, "an octave down lands at the slew's time" + at);
        const double fifth = 4800.0 * std::pow(7.0 / 12.0, (double)power);
        const int fifthUp = samplesToLand(-7.f / 12.f, 0.f, 0.1f, power), fifthDown = samplesToLand(7.f / 12.f, 0.f, 0.1f, power);
        check(std::fabs(fifthUp - fifth) <= 1.0 && std::fabs(fifthDown - fifth) <= 1.0,
              "a fifth lands at the slew's time times (7/12) to the power" + at);
        check(fifthUp < octaveUp, "a fifth lands before an octave" + at);
    }
}

// Fully left, a move to a non-zero target puts the slew's value exactly on it by the slew's time, so a held channel's
// slew has nothing left to do, at 100 ms and 1 s an octave, up and down.
void testLandsOnNonZeroTargets() {
    using hi::dsp::glide::shapePower;
    for (float sec : {0.1f, 1.f})
        for (float shape : {-1.f, -0.95f, -0.85f}) {
            const float power = shapePower(shape);
            hi::dsp::glide::Slew up, down;
            up.reset(0.f); down.reset(6.f);
            const int n = (int)(sec * 48000.f) + 1;
            run(up, 1.f, sec, n, power);
            run(down, 5.f, sec, n, power);
            check(landed(up, 1.f) && landed(down, 5.f), "fully left, a move lands exactly on a non-zero target by the slew's time, at " +
                  std::to_string(sec) + " s an octave and a shape of " + std::to_string(shape));
        }
}

// At a shape of 0 every sample moves the same distance, an octave times dt over the slew's time.
void testShapeZeroConstantRate() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    double prev = 0.0, worst = 0.0;
    for (int i = 0; i < 4799; ++i) {
        const double y = s.process(1.f, 0.1f, 1.f, 1.f, kDt);
        worst = std::fmax(worst, std::fabs((y - prev) - (double)kDt / 0.1));
        prev = y;
    }
    check(worst < 1e-7, "at a shape of 0 every sample moves an octave times dt over the slew's time");
}

// Left starts fast and finishes slow, right starts slow and finishes fast: at half the octave's time, a shape fully left
// is past halfway and one fully right short of it, and their steps shrink and grow.
void testLeftFastRightSlow() {
    using hi::dsp::glide::shapePower;
    hi::dsp::glide::Slew left, right;
    left.reset(0.f); right.reset(0.f);
    double l = 0.0, r = 0.0, lStep = 1.0, rStep = 0.0;
    bool shrinking = true, growing = true;
    for (int i = 0; i < 2400; ++i) {
        left.process(1.f, 0.1f, shapePower(-1.f), shapePower(-1.f), kDt);
        right.process(1.f, 0.1f, shapePower(1.f), shapePower(1.f), kDt);
        const double nl = left.out, nr = right.out;
        shrinking = shrinking && nl - l < lStep;
        growing = growing && nr - r > rStep;
        lStep = nl - l; rStep = nr - r; l = nl; r = nr;
    }
    check(l > 0.5 && r < 0.5, "at half an octave's time, fully left is past halfway and fully right short of it");
    check(shrinking, "fully left, each step is smaller than the last");
    check(growing, "fully right, each step is larger than the last");
}

// At a shape of 0 a ramp slower than the slew passes straight through, and a faster one moves at the slew's rate.
void testRamps() {
    hi::dsp::glide::Slew slow, fast;
    slow.reset(0.f); fast.reset(0.f);
    bool passes = true, limited = true;
    double prev = 0.0;
    for (int i = 1; i <= 2000; ++i) {
        const float t = 5.f * kDt * (float)i;                      // 5 V/s, half the slew's 10 V/s
        passes = passes && run(slow, t, 0.1f, 1) == t;
        const double y = run(fast, 20.f * kDt * (float)i, 0.1f, 1); // 20 V/s
        limited = limited && std::fabs((y - prev) - (double)kDt / 0.1) < 1e-7;
        prev = y;
    }
    check(passes, "a ramp slower than the slew passes straight through at a shape of 0");
    check(limited, "a ramp faster than the slew moves at the slew's rate at a shape of 0");
}

// Follows input(t) from its start for seconds at sample time dt and returns the largest gap over the last half, in
// cents, and whether the output was exactly the input on every sample of it.
template <typename F> double followGap(F input, float sec, float shape, float dt, float seconds, bool* exact = nullptr) {
    const float power = hi::dsp::glide::shapePower(shape);
    hi::dsp::glide::Slew s;
    s.reset(input(0.0));
    const int n = (int)(seconds / dt);
    double worst = 0.0;
    bool same = true;
    for (int i = 1; i <= n; ++i) {
        const float t = input(i * (double)dt);
        const float y = s.process(t, sec, power, power, dt);
        if (i > n / 2) { worst = std::fmax(worst, std::fabs((double)t - y) * 1200.0); same = same && y == t; }
    }
    if (exact) *exact = same;
    return worst;
}

// How the law follows a moving input at each shape. Fully left the slow finish trails it by a steady gap: 43 cents
// behind a ramp at half the slew's rate, and up to 55 cents behind a 1 Hz LFO of ±1 V, at 100 ms an octave. Right of
// 0 a smooth input passes untouched: that LFO at 1 s an octave passes exactly at +0.5 and +1, where at 0 it lags
// over 12 semitones. Right of 0 an input whose step a sample is above (dt / T)^(1 / power) octaves falls behind and
// crawls, so the sample rate decides: a 6.5 Hz LFO of ±1 V at 1 s an octave and +0.5 lags about 12 semitones at
// 48 kHz and passes exactly at 96 kHz.
void testMovingInputsByShape() {
    const double pi = 3.14159265358979;
    auto ramp = [](double t) { return (float)(5.0 * t); };
    auto lfo1 = [pi](double t) { return (float)std::sin(2.0 * pi * t); };
    auto lfo65 = [pi](double t) { return (float)std::sin(2.0 * pi * 6.5 * t); };
    check(std::fabs(followGap(ramp, 0.1f, -1.f, kDt, 0.5f) - 43.0) < 0.5, "fully left, a ramp at half the slew's rate trails it by 43 cents");
    check(std::fabs(followGap(lfo1, 0.1f, -1.f, kDt, 3.f) - 55.3) < 0.5, "fully left, a 1 Hz LFO trails it by up to 55 cents");
    bool exact = false;
    followGap(lfo1, 1.f, 0.5f, kDt, 3.f, &exact);
    check(exact, "at +0.5, a 1 Hz LFO passes a 1 s/oct slew exactly");
    followGap(lfo1, 1.f, 1.f, kDt, 3.f, &exact);
    check(exact, "fully right, a 1 Hz LFO passes a 1 s/oct slew exactly");
    check(followGap(lfo1, 1.f, 0.f, kDt, 3.f) > 1200.0, "at 0, a 1 Hz LFO lags a 1 s/oct slew by over an octave");
    check(followGap(lfo65, 1.f, 0.5f, kDt, 3.f) > 1100.0, "at +0.5, a 6.5 Hz LFO falls far behind a 1 s/oct slew at 48 kHz");
    followGap(lfo65, 1.f, 0.5f, 1.f / 96000.f, 3.f, &exact);
    check(exact, "at +0.5, a 6.5 Hz LFO passes a 1 s/oct slew exactly at 96 kHz");
}

// Moving the shape or time knobs mid-move changes the rest of the move without a jump, and it still lands: on each
// sample a knob moves during a two-octave move at about 1 s an octave, the value moves less than a thousandth of an
// octave, and the move ends fully left on its non-zero target.
void testKnobsMoveMidMove() {
    using hi::dsp::glide::shapePower;
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    double prev = 0.0, biggest = 0.0, atLastChange = 0.0;
    bool done = false;
    for (int i = 0; i < 400000 && !done; ++i) {
        const float shape = i < 5000 ? -1.f : i < 15000 ? 1.f : i < 25000 ? -0.3f : -1.f;
        const float sec = i < 10000 ? 1.f : i < 20000 ? 0.5f : 2.f;
        s.process(2.f, sec, shapePower(shape), shapePower(shape), kDt);
        if (i == 5000 || i == 10000 || i == 15000 || i == 20000 || i == 25000) biggest = std::fmax(biggest, std::fabs(s.out - prev));
        if (i == 25000) atLastChange = s.out;
        prev = s.out;
        done = landed(s, 2.f);
    }
    check(atLastChange < 1.9, "the knobs all move mid-move");
    check(biggest < 1e-3, "on each sample a shape or time knob moves, the move goes on without a jump");
    check(done, "a move whose shape and time knobs move still lands");
}

// A reversal with Rise and Fall apart: rising fully right, then falling fully left from wherever it got to.
void testReversal() {
    using hi::dsp::glide::shapePower;
    const float rise = shapePower(1.f), fall = shapePower(-1.f);
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    float y = 0.f;
    for (int i = 0; i < 1200; ++i) y = s.process(1.f, 0.1f, rise, fall, kDt);
    const double up = 1.0 - std::sqrt(0.75);                    // a quarter of an octave's time at a power of 2
    check(std::fabs(y - up) < 1e-5, "rising, it follows the rise shape's power");
    const double f = (double)y;
    const double first = f - std::pow(std::pow(f, 0.1) - (double)kDt / 0.1, 10.0);
    const float down = s.process(0.f, 0.1f, rise, fall, kDt);
    check(std::fabs((f - down) - first) < 1e-6, "falling, its first step follows the fall shape's power");
    int n = 1;
    while (!landed(s, 0.f) && n < 10000) { s.process(0.f, 0.1f, rise, fall, kDt); ++n; }
    check(std::fabs(n - 4800.0 * std::pow(f, 0.1)) <= 1.0, "falling, it lands at the slew's time times the distance to the fall power");
}

// A longer slew time mid-move slows the rest of it: halfway through a 100 ms octave, 200 ms takes the other half in 100 ms.
void testTimeChangeMidMove() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    run(s, 1.f, 0.1f, 2400);
    int n = 0;
    while (!landed(s, 1.f) && n < 10000) { run(s, 1.f, 0.2f, 1); ++n; }
    check(n >= 4800 && n <= 4801, "the rest of a move takes its distance at the new time");
}

// Slew off mid-move, or a time at or below 0.1 ms, lands on the target at once; turned on again, the next move starts
// from there.
void testSlewOffOnMidMove() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    check(run(s, 1.f, 0.1f, 1000) < 1.f, "the move is under way");
    check(run(s, 1.f, 0.f, 1) == 1.f, "slew off mid-move lands on the target at once");
    hi::dsp::glide::Slew shortest;
    shortest.reset(0.f);
    run(shortest, 1.f, 0.1f, 1000);
    check(run(shortest, 1.f, hi::consts::MIN_SEC, 1) == 1.f, "a slew time of 0.1 ms mid-move lands on the target at once");
    const float first = run(s, 2.f, 0.1f, 1);
    check(std::fabs(first - (1.f + kDt / 0.1f)) < 1e-6f, "turned on again, the next move starts from where it landed");
}

// In Post the slew feeds the quantizer latch, as process() does: after a jump from C4 to a held
// A3 in C major with a 50 ms slew, the slew lands on A3 itself, so a strength below 100% plays A3
// too. A 10 s glide to a held 7 V lands on it as well.
void testPostLandsOnHeldNote() {
    const std::vector<uint8_t> major = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    const hi::dsp::TuningTable table = hi::dsp::tableForSettings(0, 12, 9, 0.f, {}, 0, major);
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

    for (float shape : {-1.f, 0.f, 1.f}) {
        const float power = hi::dsp::glide::shapePower(shape);
        hi::dsp::glide::Slew longGlide;
        longGlide.reset(6.f);
        check(run(longGlide, 7.f, 10.f, 11 * 48000, power) == 7.f,
              "a 10 s octave from 6 V lands on a held 7 V at a shape of " + std::to_string((int)shape));
    }
}

// While a channel doesn't glide, its slew follows the target, so turning the glide on with the
// target held keeps the output where it is.
void testOffThenOnKeepsValue() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    run(s, 2.f, 0.f, 100);                                     // slew off, holding 2 V
    check(run(s, 2.f, 0.1f, 1) == 2.f, "turning the glide on with the target held keeps the output");
    check(run(s, 2.5f, 0.1f, 1) > 2.f, "the glide then starts from the held value");
}

// Constant time: runs the slew toward target for n samples with the given time and curves; returns the last value.
float runConstant(hi::dsp::glide::Slew& s, float target, float sec, int n, const hi::dsp::glide::Curve& rise,
                  const hi::dsp::glide::Curve& fall, float dt = kDt) {
    float y = 0.f;
    for (int i = 0; i < n; ++i) y = s.processConstant(target, sec, rise, fall, dt);
    return y;
}
float runConstant(hi::dsp::glide::Slew& s, float target, float sec, int n) {
    const hi::dsp::glide::Curve line;
    return runConstant(s, target, sec, n, line, line);
}

// The curve's ends, its rise and its mirror image: every shape starts at 0 and ends at 1, rising all the way; 0 is the
// straight line; -s is s turned end for end; and below 0 it's past halfway at half the time, above 0 short of it, the
// more so the further the knob is from 0.
void testCurve() {
    using hi::dsp::glide::Curve;
    bool ends = true, rising = true, mirrored = true;
    for (float shape : {-1.f, -0.6f, -0.01f, 0.f, 0.01f, 0.6f, 1.f}) {
        const Curve c = Curve::forShape(shape), m = Curve::forShape(-shape);
        ends = ends && c.at(0.0) == 0.0 && std::fabs(c.at(1.0) - 1.0) < 1e-12;
        for (int i = 0; i < 1000; ++i) {
            const double p = i / 1000.0, q = (i + 1) / 1000.0;
            rising = rising && c.at(q) > c.at(p);
            mirrored = mirrored && std::fabs(m.at(p) - (1.0 - c.at(1.0 - p))) < 1e-12;
        }
    }
    check(ends, "every shape's curve starts at 0 and ends at 1");
    check(rising, "every shape's curve rises all the way");
    check(mirrored, "a shape's curve turned end for end is its opposite's");
    bool straight = true;
    for (int i = 0; i <= 100; ++i) straight = straight && Curve::forShape(0.f).at(i / 100.0) == i / 100.0;
    check(straight, "a shape of 0 is the straight line");
    check(std::fabs(Curve::forShape(-1.f).at(0.5) - 0.881) < 1e-3 && std::fabs(Curve::forShape(1.f).at(0.5) - 0.119) < 1e-3,
          "at half its time a glide is 88% of the way fully left and 12% fully right");
    check(Curve::forShape(-1.f).at(0.5) > Curve::forShape(-0.3f).at(0.5) && Curve::forShape(-0.3f).at(0.5) > 0.5 &&
          Curve::forShape(1.f).at(0.5) < Curve::forShape(0.3f).at(0.5) && Curve::forShape(0.3f).at(0.5) < 0.5,
          "the further the knob from 0, the stronger the curve");
}

// A cached curve equals Curve::forShape() for every knob position, as the knob moves and when it stops, and a fresh
// cache holds the straight line of a knob at 0.
void testShapeCurveCache() {
    using hi::dsp::glide::Curve;
    hi::dsp::glide::ShapeCurve fresh;
    check(fresh.get(0.f).k == 0.0 && fresh.get(0.f).invSpan == 0.0, "a fresh cache gives a knob at 0 its straight line");
    hi::dsp::glide::ShapeCurve cached;
    bool same = true;
    for (int i = 0; i <= 1000; ++i) {
        const float shape = (float)((i * 37) % 1001) / 500.f - 1.f;   // jumps around -1 to 1
        const Curve want = Curve::forShape(shape);
        same = same && cached.get(shape).k == want.k && cached.get(shape).invSpan == want.invSpan &&
               cached.get(shape).k == want.k;
    }
    check(same, "a cached curve equals forShape at every position, moved or held");
}

// Progress's per-sample value follows its curve over a 10 s glide whose time shortens a quarter in, and ends at 1; a new
// glide on another curve starts that curve over, and one on the same curve follows it again.
void testProgressFollowsCurve() {
    using hi::dsp::glide::Curve;
    for (float shape : {-0.4f, 0.f, 0.7f}) {
        const Curve c = Curve::forShape(shape);
        hi::dsp::glide::Progress pr;
        pr.start(c);
        double worst = 0.0, last = 0.0;
        int n = 0;
        while (!pr.done()) {
            const double d = (double)kDt / (n < 100000 ? 10.0 : 7.5);
            const double before = pr.p;
            last = pr.advance(d);
            if (!pr.done()) worst = std::fmax(worst, std::fabs(last - c.at(before + d)));
            ++n;
        }
        check(worst < 1e-9 && last == 1.0, "a glide's progress follows its curve within 1e-9 through a time change, and ends at 1, at a shape of " +
              std::to_string(shape));
    }
    hi::dsp::glide::Progress pr;
    const Curve a = Curve::forShape(0.7f), b = Curve::forShape(-0.4f);
    pr.start(a);
    pr.advance(0.25);
    pr.start(b);
    check(std::fabs(pr.advance(0.25) - b.at(0.25)) < 1e-12, "a new glide on another curve starts that curve over");
    pr.start(b);
    pr.advance(0.25);
    check(std::fabs(pr.advance(0.25) - b.at(0.5)) < 1e-12, "a new glide on the same curve follows it again");
}

// Every move takes the slew's time whatever its distance: at 100 ms, an octave and a semitone, up and down, each land
// on the 4,800th sample at shapes -1, 0 and 1. At 0 a glide is halfway at half the time; at -1 before then, and at 1
// after. Each move starts with a jump, from a value settled at its start.
void testConstantTimes() {
    using hi::dsp::glide::Curve;
    for (float shape : {-1.f, 0.f, 1.f}) {
        const Curve c = Curve::forShape(shape);
        const std::string at = " at a shape of " + std::to_string((int)shape);
        for (float distance : {1.f, 1.f / 12.f, -1.f, -1.f / 12.f}) {
            hi::dsp::glide::Slew s;
            s.reset(2.f);
            const float to = 2.f + distance;
            int halfway = -1, landed = -1;
            float atHalfTime = 0.f;
            for (int i = 1; i <= 6000; ++i) {
                const float y = s.processConstant(to, 0.1f, c, c, kDt);
                if (halfway < 0 && std::fabs(y - 2.f) >= std::fabs(distance) * 0.5f) halfway = i;
                if (landed < 0 && y == to) landed = i;
                if (i == 2400) atHalfTime = y;
            }
            const std::string what = (std::fabs(distance) == 1.f ? " an octave " : " a semitone ") + std::string(distance > 0.f ? "up" : "down") + at;
            check(landed == 4800, "a 100 ms Constant time glide lands at the slew's time:" + what);
            if (shape < 0.f) check(halfway > 0 && halfway < 2400, "a glide is halfway before half its time:" + what);
            if (shape == 0.f) check(std::fabs(atHalfTime - (2.f + distance * 0.5f)) < 1e-6f, "a glide is halfway at half its time:" + what);
            if (shape > 0.f) check(halfway > 2400, "a glide is halfway after half its time:" + what);
        }
    }
}

// An upward glide follows the rise shape's curve and a downward one the fall shape's.
void testConstantRiseAndFall() {
    using hi::dsp::glide::Curve;
    const Curve rise = Curve::forShape(0.8f), fall = Curve::forShape(-0.5f);
    hi::dsp::glide::Slew up; up.reset(0.f);
    hi::dsp::glide::Slew down; down.reset(1.f);
    const float u = runConstant(up, 1.f, 0.1f, 1200, rise, fall), d = runConstant(down, 0.f, 0.1f, 1200, rise, fall);
    check(std::fabs(u - (float)rise.at(0.25)) < 1e-6f, "an upward glide follows the rise shape's curve");
    check(std::fabs(d - (float)(1.0 - fall.at(0.25))) < 1e-6f, "a downward glide follows the fall shape's curve");
}

// A glide keeps the curve it started with: a shape knob moved mid-glide leaves the rest of it on its curve, and the
// next glide takes the knob's new curve.
void testConstantKeepsItsCurve() {
    using hi::dsp::glide::Curve;
    const Curve first = Curve::forShape(0.9f), moved = Curve::forShape(-0.9f);
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    runConstant(s, 1.f, 0.1f, 1200, first, first);
    const float y = runConstant(s, 1.f, 0.1f, 1200, moved, moved);
    check(std::fabs(y - (float)first.at(0.5)) < 1e-6f, "a shape moved mid-glide leaves the glide on the curve it started with");
    runConstant(s, 1.f, 0.1f, 2400, moved, moved);
    const float next = runConstant(s, 2.f, 0.1f, 1200, moved, moved);
    check(std::fabs(next - (float)(1.0 + moved.at(0.25))) < 1e-6f, "the next glide takes the moved knob's curve");
}

// A jump of the target during a glide starts a new one from the value, over the whole time; a change of the slew time
// during one changes the speed of the rest of it, and a time of 0 lands it at once.
void testConstantChangesDuringGlide() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    runConstant(s, 1.f, 0.1f, 2400);                           // halfway to 1 V
    float y = runConstant(s, 2.f, 0.1f, 2400);
    check(std::fabs(y - 1.25f) < 1e-5f, "a new note mid-glide starts a new glide from the value");
    y = runConstant(s, 2.f, 0.1f, 2399);
    check(y < 2.f && runConstant(s, 2.f, 0.1f, 1) == 2.f, "the new glide lands at the whole slew's time");

    hi::dsp::glide::Slew slower;
    slower.reset(0.f);
    runConstant(slower, 1.f, 0.1f, 2400);
    int n = 0;
    y = 0.f;
    while (y < 1.f && n < 10000) { y = runConstant(slower, 1.f, 0.2f, 1); ++n; }
    check(n == 4800, "a longer slew time mid-glide takes the rest at the new time's speed");

    hi::dsp::glide::Slew cut;
    cut.reset(0.f);
    runConstant(cut, 1.f, 0.1f, 100);
    check(runConstant(cut, 1.f, 0.f, 1) == 1.f, "a slew time of 0 mid-glide lands on the target at once");
}

// The target moving at up to 40 V/s passes straight through: after a glide the value follows it exactly, and during one
// it moves the value while the gap left at the jump closes along the curve. A step of more than 40 V/s's share of a
// sample is a jump, and glides, at 48 and 96 kHz alike.
void testConstantMovingTarget() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    bool follows = true;
    for (int i = 1; i <= 1000; ++i) {
        const float t = 39.f * kDt * (float)i;                     // a ramp at 39 V/s
        follows = follows && runConstant(s, t, 0.1f, 1) == t;
    }
    check(follows, "a settled slew follows a ramp under 40 V/s exactly");

    hi::dsp::glide::Slew g;
    g.reset(0.f);
    bool tracks = true;
    for (int i = 1; i <= 4800; ++i) {
        const float t = 1.f + 1e-5f * (float)(i - 1);              // a jump to 1 V, then a ramp at 0.48 V/s
        const float y = runConstant(g, t, 0.1f, 1);
        if (i < 4800) tracks = tracks && std::fabs(y - (t - (1.f - (float)i / 4800.f))) < 1e-5f;
        else tracks = tracks && y == t;
    }
    check(tracks, "during a glide the target's movement moves the value while the gap closes along the curve");

    for (float dt : {kDt, 1.f / 96000.f}) {
        const std::string rate = dt == kDt ? " at 48 kHz" : " at 96 kHz";
        hi::dsp::glide::Slew under, over;
        under.reset(0.f); over.reset(0.f);
        const hi::dsp::glide::Curve line;
        check(runConstant(under, 39.f * dt, 0.1f, 1, line, line, dt) == 39.f * dt, "a step at 39 V/s is followed at once" + rate);
        check(runConstant(over, 41.f * dt, 0.1f, 1, line, line, dt) < 41.f * dt, "a step at 41 V/s glides" + rate);
    }
}

// Switching Constant time never jumps: turned on while the follower is mid-move, a glide starts from the value over the
// whole time; turned off mid-glide, the follower carries on from the value; and turned on again, it starts afresh
// rather than resuming the glide it left.
void testConstantSwitching() {
    hi::dsp::glide::Slew s;
    s.reset(0.f);
    const float mid = run(s, 1.f, 0.1f, 1200);                  // the follower a quarter of the way
    const float first = runConstant(s, 1.f, 0.1f, 1);
    check(std::fabs(first - (mid + (1.f - mid) / 4800.f)) < 1e-6f, "turned on mid-move, a glide starts from the value");
    int n = 1;
    while (runConstant(s, 1.f, 0.1f, 1) < 1.f && n < 10000) ++n;
    check(n + 1 == 4800, "that glide takes the whole slew time");

    hi::dsp::glide::Slew t;
    t.reset(0.f);
    const float atSwitch = runConstant(t, 1.f, 0.1f, 1200);
    const float follower = run(t, 1.f, 0.1f, 1);
    check(std::fabs(follower - (atSwitch + kDt / 0.1f)) < 1e-6f, "turned off mid-glide, the follower carries on from the value");
    const float atReturn = run(t, 1.f, 0.1f, 1199);
    const float again = runConstant(t, 1.f, 0.1f, 1);
    check(std::fabs(again - (atReturn + (1.f - atReturn) / 4800.f)) < 1e-6f, "turned on again, a glide starts afresh from the value");
}

} // namespace

namespace pqtests {

// Returns 0 when every slew test passes.
int run_slew_tests() {
    testKnobTaper();
    testKnobTimeCache();
    testKnobsAtZero();
    testShapePower();
    testOctaveAndFifthTimes();
    testLandsOnNonZeroTargets();
    testShapeZeroConstantRate();
    testLeftFastRightSlow();
    testRamps();
    testMovingInputsByShape();
    testKnobsMoveMidMove();
    testReversal();
    testTimeChangeMidMove();
    testSlewOffOnMidMove();
    testPostLandsOnHeldNote();
    testOffThenOnKeepsValue();
    testCurve();
    testShapeCurveCache();
    testProgressFollowsCurve();
    testConstantTimes();
    testConstantRiseAndFall();
    testConstantKeepsItsCurve();
    testConstantChangesDuringGlide();
    testConstantMovingTarget();
    testConstantSwitching();
    if (failures) std::fprintf(stderr, "Slew tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
