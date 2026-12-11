// Unit tests for hi::dsp::Vibrato and the oscillator it runs on (Vibrato in docs/design.md): the sine against
// std::sin, the vibrato's rate, depth each way and onset delay, a restart of one channel's, and that a delay set while
// it plays doesn't stop it; its shapes: each wave and Width, Offset, the start on the note, Swell, Drift, and changes
// mid-cycle keeping the phase; and DEPTH's taper, its depth in steps and a depth of its own on each side of the note.
// The engine's note changes that restart it are checked in tests/ChangeGateTests.cpp, and how the engine wires it,
// with strum holding the note, through the real module by module_check.
#include "../src/core/Vibrato.hpp"
#include "TuningLookups.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Vibrato test failed: %s\n", what.c_str()); ++failures; }
}

const float kDt = 1.f / 48000.f;

// A generator for a vibrato with no Drift, which draws nothing.
float noRandom() { return 0.5f; }

const double kTwoPi = 6.283185307179586;

hi::dsp::VibratoKnobs settings(float rateHz, float depthCents, float delaySec) {
    hi::dsp::VibratoKnobs s;
    s.rateHz = rateHz; s.depthUpCents = depthCents; s.depthDownCents = depthCents; s.delaySec = delaySec;
    return s;
}

// Channel c's next n samples of vibrato, in volts.
std::vector<float> run(hi::dsp::Vibrato& v, int c, const hi::dsp::VibratoKnobs& s, int n) {
    std::vector<float> out((size_t)n);
    for (int i = 0; i < n; ++i) out[(size_t)i] = v.process(c, s, kDt);
    return out;
}

// The vibrato `samples` after its cycle started, as the depth times sin(2π × rate × time).
double expected(const hi::dsp::VibratoKnobs& s, int samples) {
    return s.depthUpCents / 1200.0 * std::sin(kTwoPi * s.rateHz * samples * (double)kDt);
}

// The largest difference between `out` from sample `from` on and the vibrato whose cycle started at `from`.
double worstFromStart(const std::vector<float>& out, const hi::dsp::VibratoKnobs& s, int from) {
    double worst = 0.0;
    for (size_t i = (size_t)from; i < out.size(); ++i) worst = std::max(worst, std::fabs(out[i] - expected(s, (int)i - from)));
    return worst;
}

// The first sample of `out` away from 0, or -1.
int firstMoving(const std::vector<float>& out) {
    for (size_t i = 0; i < out.size(); ++i) if (out[i] != 0.f) return (int)i;
    return -1;
}

// The sine is within 4e-6 of std::sin over several cycles either side of 0, and exactly 0 at a whole cycle, where a
// vibrato starts.
void testSine() {
    double worst = 0.0;
    for (int i = -200000; i <= 300000; ++i) {
        const double cycles = i / 100000.0 + 1e-7;
        worst = std::max(worst, std::fabs(hi::dsp::sineOfCycles(cycles) - std::sin(kTwoPi * cycles)));
    }
    check(worst < 4e-6, "the sine is within 4e-6 of std::sin from -2 to 3 cycles (worst " + std::to_string(worst) + ")");
    check(hi::dsp::sineOfCycles(0.0) == 0.f && hi::dsp::sineOfCycles(3.0) == 0.f, "the sine of a whole cycle is 0");
    check(std::fabs(hi::dsp::sineOfCycles(0.25) - 1.0) < 4e-6 && std::fabs(hi::dsp::sineOfCycles(0.75) + 1.0) < 4e-6,
          "the sine peaks at 1 a quarter cycle in and at -1 three quarters in");
}

// At 0.1, 5 and 20 Hz the vibrato is the depth times the sine of its rate, sample by sample over a whole cycle and
// more, so at 5 Hz it peaks 2,400 samples in, a quarter of its 9,600-sample cycle.
void testRate() {
    for (float hz : {0.1f, 5.f, 20.f}) {
        const hi::dsp::VibratoKnobs s = settings(hz, 100.f, 0.f);
        hi::dsp::Vibrato v(noRandom);
        v.restart(0);
        const std::vector<float> out = run(v, 0, s, (int)(48000.f / hz * 1.5f));
        check(worstFromStart(out, s, 0) < 1e-6, std::to_string(hz) + " Hz: the vibrato is the depth times sin(2π × rate × time)");
    }
    const hi::dsp::VibratoKnobs s = settings(5.f, 100.f, 0.f);
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    const std::vector<float> out = run(v, 0, s, 9600);
    check(std::max_element(out.begin(), out.end()) - out.begin() == 2400, "5 Hz peaks 2,400 samples in");
}

// The vibrato moves the pitch by its depth each way: ±20 and ±100 cents, as volts at 1 V per octave.
void testDepth() {
    for (float cents : {20.f, 100.f}) {
        hi::dsp::Vibrato v(noRandom);
        v.restart(0);
        const std::vector<float> out = run(v, 0, settings(5.f, cents, 0.f), 9600);
        const float top = *std::max_element(out.begin(), out.end()), bottom = *std::min_element(out.begin(), out.end());
        check(std::fabs(top - cents / 1200.f) < 1e-6f && std::fabs(bottom + cents / 1200.f) < 1e-6f,
              std::to_string(cents) + " cents: the vibrato moves the pitch that far up and down");
    }
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    const std::vector<float> out = run(v, 0, settings(5.f, 0.f, 0.f), 9600);
    check(firstMoving(out) < 0, "a depth of 0 moves nothing");
}

// The vibrato starts its delay after a restart: 0 for 0.25 s, 12,000 samples give or take one, then its cycle from
// its start, whose first sample is 0.
void testDelay() {
    const hi::dsp::VibratoKnobs s = settings(5.f, 50.f, 0.25f);
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    const std::vector<float> out = run(v, 0, s, 30000);
    const int moving = firstMoving(out);
    check(moving >= 12000 && moving <= 12002, "a 0.25 s delay holds the vibrato at 0 for 12,000 samples (it moves at " +
          std::to_string(moving) + ")");
    check(moving > 0 && worstFromStart(out, s, moving - 1) < 1e-6, "after the delay the vibrato runs its cycle from its start");
}

// A restart starts the vibrato's delay and cycle again, on its channel only.
void testRestart() {
    const hi::dsp::VibratoKnobs s = settings(5.f, 50.f, 0.1f);
    hi::dsp::Vibrato v(noRandom);
    v.restart(0); v.restart(1);
    std::vector<float> ch0, ch1;
    for (int i = 0; i < 20000; ++i) {                  // both channels, past the delay
        ch0.push_back(v.process(0, s, kDt)); ch1.push_back(v.process(1, s, kDt));
    }
    const int onset = firstMoving(ch0) - 1;
    check(onset >= 4800 && onset <= 4801 && ch0.back() != 0.f, "the vibrato starts after its delay and runs");
    v.restart(0);                                      // channel 0 restarted, as at a new note
    for (int i = 0; i < 20000; ++i) {
        ch0.push_back(v.process(0, s, kDt)); ch1.push_back(v.process(1, s, kDt));
    }
    const std::vector<float> afterChange(ch0.begin() + 20000, ch0.end());
    const int restartOnset = firstMoving(afterChange) - 1;
    check(restartOnset >= 4800 && restartOnset <= 4801, "a restart holds channel 0's vibrato at 0 for its 0.1 s delay");
    check(worstFromStart(afterChange, s, restartOnset) < 1e-6, "then channel 0 runs its cycle from its start");
    check(worstFromStart(ch1, s, onset) < 1e-6, "channel 1 runs on without a restart");
}

// A vibrato that has started keeps running when a longer delay is set while it plays, and the next note waits for it.
void testDelayChangeWhilePlaying() {
    hi::dsp::VibratoKnobs s = settings(5.f, 50.f, 0.f);
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    std::vector<float> out = run(v, 0, s, 4800);
    s.delaySec = 1.f;
    const std::vector<float> more = run(v, 0, s, 4800);
    out.insert(out.end(), more.begin(), more.end());
    check(worstFromStart(out, s, 0) < 1e-6, "a delay set while the vibrato plays doesn't stop it");
    v.restart(0);                                      // the next note
    const std::vector<float> next = run(v, 0, s, 48100);
    const int moving = firstMoving(next);
    check(moving >= 48000 && moving <= 48002, "the next note waits for the new delay, 1 s");
}

// ── The shapes: Wave, Width, Offset, Swell and Drift ──────────────────────────────────────────────────────────────

// The generator Drift draws from in the shape tests: the values of `draws` in turn, each draw counted in `drawn`.
std::vector<float> draws;
size_t drawn = 0;
float nextDraw() { const float u = draws.empty() ? 0.5f : draws[drawn % draws.size()]; ++drawn; return u; }
void setDraws(const std::vector<float>& d) { draws = d; drawn = 0; }

// A vibrato at `hz` and 100 cents with no delay, playing `wave` at `width`.
hi::dsp::VibratoKnobs shaped(float hz, hi::dsp::Wave wave, float width) {
    hi::dsp::VibratoKnobs s = settings(hz, 100.f, 0.f);
    s.wave = wave; s.width = width;
    return s;
}

const double kD = 100.0 / 1200.0;                      // shaped()'s depth, in volts

// The index of the largest and of the smallest of out[from] to out[to - 1].
size_t argMax(const std::vector<float>& out, size_t from, size_t to) {
    return (size_t)(std::max_element(out.begin() + (long)from, out.begin() + (long)to) - out.begin());
}
size_t argMin(const std::vector<float>& out, size_t from, size_t to) {
    return (size_t)(std::min_element(out.begin() + (long)from, out.begin() + (long)to) - out.begin());
}

// The largest move between neighbouring samples of `out`.
double largestStep(const std::vector<float>& out) {
    double worst = 0.0;
    for (size_t i = 1; i < out.size(); ++i) worst = std::max(worst, (double)std::fabs(out[i] - out[i - 1]));
    return worst;
}

// Whether out[from] to out[to] lie on the straight line between out[from] and out[to].
bool straight(const std::vector<float>& out, size_t from, size_t to) {
    for (size_t i = from; i <= to; ++i) {
        const double line = out[from] + (out[to] - out[from]) * (double)(i - from) / (double)(to - from);
        if (std::fabs(out[i] - line) > 1e-6) return false;
    }
    return true;
}

// The samples of `out` lower than the one before.
int falls(const std::vector<float>& out) {
    int n = 0;
    for (size_t i = 1; i < out.size(); ++i) n += out[i] < out[i - 1];
    return n;
}

// The samples where `out` passes 0 climbing, from below 0 to 0 or above, which ends each cycle at an offset of 0.
std::vector<size_t> climbingZeros(const std::vector<float>& out) {
    std::vector<size_t> at;
    for (size_t i = 1; i < out.size(); ++i) if (out[i - 1] < 0.f && out[i] >= 0.f) at.push_back(i);
    return at;
}

// At a half width the bend reads every phase as it is, exactly, as a new one and set back from another width, so the
// default sine plays as before the shapes.
void testHalfWidthIsPlain() {
    hi::dsp::WidthBend fresh, back;
    back.set(0.3f);
    back.set(0.5f);
    bool same = true;
    for (int i = 0; i < 1000000; ++i) {
        const double p = i / 1000000.0 + 3e-8 * (i % 7);
        same = same && fresh(p) == p && back(p) == p;
    }
    check(same, "at a half width the bend reads every phase exactly as it is");
}

// Width's climb, trough to peak, takes its share of each cycle on the sine and the triangle: at 1 Hz and widths of 20%,
// 50% and 80%, the peak comes that share of 48,000 samples after the trough. The triangle is straight from the trough
// to the peak and from the peak to the next trough, and the sine stays round, with no corner at its peak or trough: no
// step changes by more than 1% of the largest step, where a triangle's corner changes it by twice that.
void testWidth() {
    for (float width : {0.2f, 0.5f, 0.8f}) {
        const std::string at = std::to_string((int)std::lround(width * 100.f)) + "% width: ";
        for (hi::dsp::Wave wave : {hi::dsp::Wave::Sine, hi::dsp::Wave::Triangle}) {
            const std::string what = at + (wave == hi::dsp::Wave::Sine ? "the sine" : "the triangle");
            hi::dsp::Vibrato v(noRandom);
            v.restart(0);
            const std::vector<float> out = run(v, 0, shaped(1.f, wave, width), 3 * 48000);
            const size_t trough = argMin(out, 48000, 96000);
            const size_t peak = argMax(out, trough, trough + 48000);
            const double climb = (double)(peak - trough) / 48000.0;
            check(std::fabs(climb - width) < 3.0 / 48000.0, what + " climbs from its trough to its peak in the width's share of the cycle (" +
                                                               std::to_string(climb) + ")");
            check(std::fabs(out[peak] - kD) < 1e-6 && std::fabs(out[trough] + kD) < 1e-6, what + " reaches the depth each way");
            const size_t nextTrough = argMin(out, peak, peak + 48000);
            if (wave == hi::dsp::Wave::Triangle) {
                check(straight(out, trough, peak) && straight(out, peak, nextTrough), what + " is straight on its climb and its drop");
            } else {
                double worstTurn = 0.0;
                for (size_t i = 48001; i < 96000; ++i)
                    worstTurn = std::max(worstTurn, std::fabs((double)(out[i + 1] - out[i]) - (double)(out[i] - out[i - 1])));
                check(worstTurn < 0.01 * largestStep(out), what + " has no corner");
            }
        }
    }
}

// At Width's ends the triangle and the sine are ramps, rising on every sample but the one jump down a cycle at 100%
// and falling on every sample but the jump up at 0%; the square holds its low pitch at 0% and its high one at 100%; at
// 25% the square is high for a quarter of each cycle, from its start, and low for the rest.
void testWidthEnds() {
    for (hi::dsp::Wave wave : {hi::dsp::Wave::Sine, hi::dsp::Wave::Triangle}) {
        const std::string what = wave == hi::dsp::Wave::Sine ? "the sine" : "the triangle";
        hi::dsp::Vibrato up(noRandom), down(noRandom);
        up.restart(0); down.restart(0);
        const std::vector<float> rising = run(up, 0, shaped(1.f, wave, 1.f), 2 * 48000 + 100);
        const std::vector<float> fallingOut = run(down, 0, shaped(1.f, wave, 0.f), 2 * 48000 + 100);
        std::vector<float> negated(fallingOut.size());
        for (size_t i = 0; i < negated.size(); ++i) negated[i] = -fallingOut[i];
        check(falls(rising) == 2, what + " at 100% width is a ramp up, jumping down once a cycle");
        check(falls(negated) == 2, what + " at 0% width is a ramp down, jumping up once a cycle");
    }
    for (float width : {0.f, 1.f}) {
        hi::dsp::Vibrato v(noRandom);
        v.restart(0);
        const std::vector<float> out = run(v, 0, shaped(1.f, hi::dsp::Wave::Square, width), 2 * 48000);
        const float pitch = width > 0.5f ? (float)kD : (float)-kD;
        check(std::all_of(out.begin(), out.end(), [pitch](float x) { return std::fabs(x - pitch) < 1e-7f; }),
              std::string("the square at ") + (width > 0.5f ? "100%" : "0%") + " width holds its " + (width > 0.5f ? "high" : "low") + " pitch");
    }
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    const std::vector<float> out = run(v, 0, shaped(1.f, hi::dsp::Wave::Square, 0.25f), 2 * 48000);
    int wrong = 0;
    for (size_t i = 0; i < out.size(); ++i) {
        const size_t inCycle = i % 48000;
        if (inCycle == 0 || inCycle == 12000) continue;                  // a phase step's rounding either way
        const float want = inCycle < 12000 ? (float)kD : (float)-kD;
        wrong += std::fabs(out[i] - want) > 1e-7f;
    }
    check(wrong == 0, "the square at 25% width is high for a quarter of each cycle from its start, then low (" + std::to_string(wrong) + " samples off)");
}

// Offset places the wobble so the depth stays the farthest it goes from the note: at 50 cents, the sine spans ±50
// cents at 0, 0 to +50 at +1, -50 to 0 at -1, -25 to +50 at 0.5 and -50 to +25 at -0.5. At +1 the square
// trills between the note and 50 cents above it. At a depth of 0 nothing moves at any offset.
void testOffset() {
    const double d = 50.0 / 1200.0;
    struct Case { float offset; double top, bottom; };
    for (const Case& k : {Case{0.f, d, -d}, Case{1.f, d, 0.0}, Case{-1.f, 0.0, -d}, Case{0.5f, d, -0.5 * d},
                          Case{-0.5f, 0.5 * d, -d}}) {
        hi::dsp::VibratoKnobs s = settings(5.f, 50.f, 0.f);
        s.offset = k.offset;
        hi::dsp::Vibrato v(noRandom);
        v.restart(0);
        const std::vector<float> out = run(v, 0, s, 2 * 9600);
        const float top = *std::max_element(out.begin(), out.end()), bottom = *std::min_element(out.begin(), out.end());
        check(std::fabs(top - k.top) < 1e-6 && std::fabs(bottom - k.bottom) < 1e-6,
              "offset " + std::to_string(k.offset) + ": the wobble spans " + std::to_string(k.bottom * 1200) + " to " +
              std::to_string(k.top * 1200) + " cents (" + std::to_string(bottom * 1200) + " to " + std::to_string(top * 1200) + ")");
    }
    hi::dsp::VibratoKnobs s = settings(5.f, 50.f, 0.f);
    s.offset = 1.f; s.wave = hi::dsp::Wave::Square;
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    const std::vector<float> trill = run(v, 0, s, 2 * 9600);
    check(std::all_of(trill.begin(), trill.end(), [d](float x) { return x == 0.f || std::fabs(x - d) < 1e-7; }) &&
          std::count(trill.begin(), trill.end(), 0.f) > 0 && std::count(trill.begin(), trill.end(), 0.f) < (long)trill.size(),
          "at offset +1 the square trills between the note and 50 cents above it");
    s.depthUpCents = s.depthDownCents = 0.f;
    hi::dsp::Vibrato still(noRandom);
    still.restart(0);
    const std::vector<float> none = run(still, 0, s, 9600);
    check(firstMoving(none) < 0, "at a depth of 0 nothing moves, at offset +1 too");
}

// Each cycle starts on the note's own pitch (Vibrato): the sine and the triangle, at every offset and width, start
// where the wobble meets the note, climbing, or at an offset of -1, which meets it at its peak, falling. The square
// starts on its pitch nearer the note: at +1 on the note for its low part, the rest of the cycle, at -1 on the note for
// its high part, the width's share, at 0.5 on its low pitch, and at 0 on its high one.
void testStartsOnNote() {
    for (hi::dsp::Wave wave : {hi::dsp::Wave::Sine, hi::dsp::Wave::Triangle})
        for (float width : {0.3f, 0.5f, 0.8f})
            for (float offset : {-1.f, -0.5f, 0.f, 0.5f, 1.f}) {
                hi::dsp::VibratoKnobs s = shaped(5.f, wave, width);
                s.offset = offset;
                hi::dsp::Vibrato v(noRandom);
                v.restart(0);
                const std::vector<float> out = run(v, 0, s, 3);
                const std::string what = std::string(wave == hi::dsp::Wave::Sine ? "the sine" : "the triangle") + " at offset " +
                                         std::to_string(offset) + " and width " + std::to_string(width);
                check(std::fabs(out[0]) < 1e-6f, what + " starts on the note (" + std::to_string(out[0] * 1200.f) + " cents)");
                check(offset > -1.f ? out[1] > out[0] : out[1] < out[0], what + (offset > -1.f ? " climbs from it" : " falls from it"));
            }
    struct Case { float offset; float first; size_t firstLasts; const char* what; };
    const double d = kD;
    for (const Case& k : {Case{1.f, 0.f, 7200, "at +1 the square starts on the note for its low part"},
                          Case{-1.f, 0.f, 2400, "at -1 the square starts on the note for its high part"},
                          Case{0.5f, (float)(-0.5 * d), 7200, "at 0.5 the square starts on its low pitch, nearer the note"},
                          Case{0.f, (float)d, 2400, "at 0 the square starts on its high pitch"}}) {
        hi::dsp::VibratoKnobs s = shaped(5.f, hi::dsp::Wave::Square, 0.25f);
        s.offset = k.offset;
        hi::dsp::Vibrato v(noRandom);
        v.restart(0);
        const std::vector<float> out = run(v, 0, s, 9600);
        size_t lasts = 0;
        while (lasts < out.size() && std::fabs(out[lasts] - k.first) < 1e-7f) ++lasts;
        check(lasts + 1 >= k.firstLasts && lasts <= k.firstLasts + 1, std::string(k.what) + " (for " + std::to_string(lasts) + " samples)");
    }
}

// The swell grows the wobble evenly from nothing to its full depth over its time, counted from the delay's end: with a
// 0.1 s delay and a 0.5 s swell, the note plays exactly for the delay, then the sine times the share of the swell
// passed, and a restart starts the swell over after the delay.
void testSwell() {
    hi::dsp::VibratoKnobs s = settings(5.f, 100.f, 0.1f);
    s.swellSec = 0.5f;
    hi::dsp::Vibrato v(noRandom);
    for (int note = 0; note < 2; ++note) {
        v.restart(0);
        const std::vector<float> out = run(v, 0, s, 48000);
        const int onset = firstMoving(out) - 1;
        double worst = 0.0;
        for (size_t i = (size_t)onset; i < out.size(); ++i) {
            const int j = (int)i - onset;
            const double share = std::min(1.0, j * (double)kDt / 0.5);
            worst = std::max(worst, std::fabs(out[i] - share * expected(s, j)));
        }
        check(onset >= 4800 && onset <= 4801 && worst < 1e-6,
              std::string(note ? "after a restart" : "after the delay") + " the wobble swells evenly from nothing to its full depth over 0.5 s");
    }
}

// A Swell changed mid-swell sets how fast the wobble grows from where it is: halfway through a 0.5 s swell, a 1 s
// Swell grows the rest, from half the depth, at a second's pace. Once at full depth, a longer Swell leaves it there.
void testSwellChange() {
    hi::dsp::VibratoKnobs s = settings(5.f, 100.f, 0.f);
    s.swellSec = 0.5f;
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    run(v, 0, s, 12000);
    s.swellSec = 1.f;
    const std::vector<float> out = run(v, 0, s, 48000);
    double worst = 0.0;
    for (size_t i = 0; i < out.size(); ++i) {
        const double share = std::min(1.0, 0.5 + (double)i * (double)kDt / 1.0);
        worst = std::max(worst, std::fabs(out[i] - share * expected(s, 12000 + (int)i)));
    }
    check(worst < 1e-6, "a Swell changed mid-swell grows the rest from where it is, at its own pace");
    s.swellSec = 2.f;
    const std::vector<float> full = run(v, 0, s, 9600);
    double worstFull = 0.0;
    for (size_t i = 0; i < full.size(); ++i) worstFull = std::max(worstFull, std::fabs(full[i] - expected(s, 60000 + (int)i)));
    check(worstFull < 1e-6, "once at full depth, a longer Swell leaves it there");
}

// Drift varies each cycle's length by its draw, up to its amount either way: at 5 Hz, a 9,600-sample cycle, and 20%,
// draws of 0, 0.75, 0.25 and 0.999 make cycles 80%, 110%, 90% and almost 120% as long, in turn, each starting where
// the last ended, so the pitch never jumps: no step is larger than the fastest cycle's sine takes. At 0 it draws nothing.
void testDrift() {
    setDraws({0.f, 0.75f, 0.25f, 0.999f});
    hi::dsp::VibratoKnobs s = settings(5.f, 100.f, 0.f);
    s.drift = 0.2f;
    hi::dsp::Vibrato v(nextDraw);
    v.restart(0);
    const std::vector<float> out = run(v, 0, s, 5 * 9600);
    const std::vector<size_t> ends = climbingZeros(out);
    const double factors[] = {0.8, 1.1, 0.9, 1.1996};
    bool lengths = ends.size() >= 4;
    size_t start = 0;
    for (size_t k = 0; lengths && k < 4; ++k) {
        lengths = lengths && std::fabs((double)(ends[k] - start) - 9600.0 * factors[k]) <= 2.0;
        start = ends[k];
    }
    check(lengths, "Drift's draws make each cycle that much shorter or longer, within its amount");
    check(largestStep(out) <= kTwoPi * (100.0 / 1200.0) * (5.0 / 0.8) * (double)kDt * 1.001, "Drift never jumps the pitch");
    setDraws({0.f});
    s.drift = 0.f;
    hi::dsp::Vibrato none(nextDraw);
    none.restart(0);
    run(none, 0, s, 10 * 9600);
    check(drawn == 0, "at a Drift of 0 nothing is drawn");
}

// A change mid-cycle keeps the phase: at 1 Hz, a Wave switched a quarter cycle in plays the new wave from there, a
// Width switched an eighth in moves the triangle's next trough to its new place without moving the cycle's end, and a
// Rate doubled a quarter in ends the cycle after the rest of it at twice the pace.
void testChangesKeepThePhase() {
    hi::dsp::VibratoKnobs s = shaped(1.f, hi::dsp::Wave::Sine, 0.5f);
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    run(v, 0, s, 12000);
    s.wave = hi::dsp::Wave::Triangle;
    const std::vector<float> tri = run(v, 0, s, 24000);
    double worst = 0.0;
    for (size_t i = 0; i < tri.size(); ++i) {
        const double x = (12000.0 + (double)i) / 48000.0;
        const double want = kD * (x < 0.75 ? 2.0 - 4.0 * x : 4.0 * x - 4.0);
        worst = std::max(worst, std::fabs(tri[i] - want));
    }
    check(worst < 1e-6, "a Wave switched mid-cycle plays the new wave from the same place in the cycle");

    hi::dsp::VibratoKnobs w = shaped(1.f, hi::dsp::Wave::Triangle, 0.5f);
    hi::dsp::Vibrato b(noRandom);
    b.restart(0);
    std::vector<float> out = run(b, 0, w, 6000);
    w.width = 0.25f;
    const std::vector<float> rest = run(b, 0, w, 48000);
    out.insert(out.end(), rest.begin(), rest.end());
    const std::vector<size_t> ends = climbingZeros(out);
    const size_t trough = argMin(out, 6000, 48000);
    check(!ends.empty() && ends[0] >= 47999 && ends[0] <= 48001, "a Width switched mid-cycle leaves the cycle's end where it was");
    check(trough >= 41999 && trough <= 42001, "and puts the trough where the new width has it, an eighth before the end");

    hi::dsp::VibratoKnobs r = settings(1.f, 100.f, 0.f);
    hi::dsp::Vibrato fast(noRandom);
    fast.restart(0);
    std::vector<float> sped = run(fast, 0, r, 12000);
    r.rateHz = 2.f;
    const std::vector<float> after = run(fast, 0, r, 24000);
    sped.insert(sped.end(), after.begin(), after.end());
    const std::vector<size_t> end = climbingZeros(sped);
    check(!end.empty() && end[0] >= 29999 && end[0] <= 30001, "a Rate doubled mid-cycle runs the rest of the cycle at twice the pace");
}

// RATE's taper (rateKnobHz): off at 0, 0.1 Hz just above it and 1 kHz at the end, a decade each quarter turn, so
// 1 Hz sits at 25% of the turn, 5 Hz at 42% and 20 Hz at 58%, and past the end it stays at 1 kHz. A typed rate reads
// back as itself; 0 types off, a rate above 0 up to 0.1 Hz types the smallest turn above 0, which plays 0.1 Hz, and one
// past 1 kHz types the end.
void testRateTaper() {
    using namespace hi::dsp;
    check(rateKnobHz(0.f) == 0.f && rateKnobHz(-0.5f) == 0.f, "RATE at or below 0 is off");
    check(std::fabs(rateKnobHz(1e-6f) - 0.1f) < 1e-5f && std::fabs(rateKnobHz(1.f) - 1000.f) < 0.01f && std::fabs(rateKnobHz(1.5f) - 1000.f) < 0.01f,
          "RATE plays 0.1 Hz just above 0 and 1 kHz at its end and past it");
    struct Case { float hz, turn; };
    for (const Case& k : {Case{1.f, 0.25f}, Case{5.f, 0.42f}, Case{20.f, 0.58f}})
        check(std::fabs(rateHzTurn(k.hz) - k.turn) < 0.005f && std::fabs(rateKnobHz(rateHzTurn(k.hz)) - k.hz) < k.hz * 1e-5f,
              std::to_string(k.hz) + " Hz sits at " + std::to_string(k.turn * 100.f) + "% of the turn and reads back as itself");
    check(rateHzTurn(0.f) == 0.f && rateHzTurn(-3.f) == 0.f, "0 Hz types off");
    check(rateHzTurn(0.05f) > 0.f && rateKnobHz(rateHzTurn(0.05f)) == 0.1f && rateKnobHz(rateHzTurn(0.1f)) == 0.1f,
          "a rate above 0 up to 0.1 Hz types the smallest turn above 0, which plays 0.1 Hz");
    check(std::fabs(rateHzTurn(1000.f) - 1.f) < 1e-6f && std::fabs(rateHzTurn(5000.f) - 1.f) < 1e-6f, "1 kHz and past it type the end");
    check(rateKnobHz(ChannelKnob::defaultValue(ChannelKnob::Rate)) == 0.f, "a new channel's RATE is off");
}

// DEPTH's taper (depthKnobCents): its turn's square times 300 cents, so 10 cents sits at 18% of the turn, 50 at 41%,
// 100 at 58% and 300 at the end, and a new channel's turn plays 20 cents. In steps it plays 3 times its turn, at the
// nearest eighth step, and each eighth's turn plays it exactly. Switching to steps converts by the average step to the
// nearest eighth, and back to cents, each stopping at the other range's end.
void testDepthTaper() {
    using namespace hi::dsp;
    check(depthKnobCents(0.f) == 0.f && depthKnobCents(1.f) == 300.f && depthKnobCents(0.5f) == 75.f, "the taper plays 0, 75 and 300 cents at 0, half and the end");
    struct Case { float cents, turn; };
    for (const Case& k : {Case{10.f, 0.18f}, Case{50.f, 0.41f}, Case{100.f, 0.58f}})
        check(std::fabs(depthCentsTurn(k.cents) - k.turn) < 0.005f && std::fabs(depthKnobCents(depthCentsTurn(k.cents)) - k.cents) < 1e-4f,
              std::to_string(k.cents) + " cents sits at " + std::to_string(k.turn * 100.f) + "% of the turn");
    check(std::fabs(depthKnobCents(ChannelKnob::defaultValue(ChannelKnob::Depth)) - 20.f) < 1e-4f, "a new channel's DEPTH plays 20 cents");
    bool eighths = true;
    for (int e = 0; e <= 24; ++e) eighths = eighths && depthKnobSteps(depthStepsTurn((float)e / 8.f)) == (float)e / 8.f;
    check(eighths, "each eighth step's turn plays it exactly, 0 to 3 steps");
    check(depthKnobSteps(1.f) == 3.f && depthKnobSteps(0.05f) == 0.125f && depthKnobSteps(0.03f) == 0.125f && depthKnobSteps(0.02f) == 0.f,
          "in steps the knob plays its nearest eighth step, up to 3");
    check(depthKnobSteps(depthTurnSwitched(depthCentsTurn(20.f), true, 100.0)) == 0.25f, "20 cents in 12-EDO switches to 0.25 steps");
    check(std::fabs(depthKnobCents(depthTurnSwitched(depthStepsTurn(1.5f), false, 100.0)) - 150.f) < 1e-3f, "1.5 steps in 12-EDO switch to 150 cents");
    check(depthKnobSteps(depthTurnSwitched(1.f, true, 50.0)) == 3.f, "300 cents in 24-EDO, 6 steps, stop at 3 steps");
    check(depthTurnSwitched(1.f, false, 240.0) == 1.f, "3 steps of 5-EDO, 720 cents, stop at 300 cents");
}

// A depth in steps (stepDepthCents) from a note, up and down. In 12-EDO 1 step is 100 cents each way, an eighth 12.5
// and 3 steps 300. In 5-limit just from D, 9/8, a step up reaches 6/5 and down 16/15, so their cents differ, and 1.5
// steps up go on halfway from 6/5 to 5/4. With Steps stay in scale in C major, a step from C is a whole tone up and a
// semitone down, from E the other way round, from C#, outside the scale, to D and C, and from B up across the octave to
// C; in a scale of every note it's the tuning's step. The average step, at 0% strength, is the period over its notes:
// 100 cents in 5-limit just and Bohlen-Pierce's 13th of a tritave.
void testStepDepth() {
    using namespace hi::dsp;
    const std::vector<uint8_t> every;
    const std::vector<uint8_t> major = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    const TuningTable edo = makeEqualTable(12, 1200.0, every.data(), 0, 0);
    const TuningTable cMajor = makeEqualTable(12, 1200.0, major.data(), 12, 0);
    const TuningTable just = tableForSettings(kTuningUnequal, 12, 9, 0.f, pqtests::builtIn("5-limit just"), 0, every);
    auto near = [](float a, double b) { return std::fabs((double)a - b) < 1e-3; };
    auto at = [](int number, const TuningTable& t) { return noteOfNumber(number, t); };
    struct Case { const char* what; const TuningTable* t; int note; float steps; bool inScale; double up, down; };
    const double c = 1200.0 / std::log(2.0);
    const double d = c * std::log(9.0 / 8.0), upOne = c * std::log(6.0 / 5.0) - d, downOne = d - c * std::log(16.0 / 15.0);
    const double upHalf = upOne + 0.5 * (c * std::log(5.0 / 4.0) - c * std::log(6.0 / 5.0));
    const Case cases[] = {
        {"1 step in 12-EDO", &edo, 0, 1.f, false, 100.0, 100.0},
        {"an eighth step in 12-EDO", &edo, 0, 0.125f, false, 12.5, 12.5},
        {"3 steps in 12-EDO", &edo, 7, 3.f, false, 300.0, 300.0},
        {"1 step from D in 5-limit just", &just, 2, 1.f, false, upOne, downOne},
        {"1.5 steps up from D in 5-limit just", &just, 2, 1.5f, false, upHalf, downOne + 0.5 * (c * std::log(16.0 / 15.0))},
        {"1 scale step from C in C major", &cMajor, 0, 1.f, true, 200.0, 100.0},
        {"1 scale step from E in C major", &cMajor, 4, 1.f, true, 100.0, 200.0},
        {"1 scale step from C#, outside C major", &cMajor, 1, 1.f, true, 100.0, 100.0},
        {"2 scale steps from C#, outside C major, to E and B", &cMajor, 1, 2.f, true, 300.0, 200.0},
        {"1 scale step from B in C major, up across the octave", &cMajor, 11, 1.f, true, 100.0, 200.0},
        {"0.5 scale steps from C in C major", &cMajor, 0, 0.5f, true, 100.0, 50.0},
        {"1 scale step in a scale of every note", &edo, 3, 1.f, true, 100.0, 100.0},
        {"1 tuning step in C major, its scale ignored", &cMajor, 0, 1.f, false, 100.0, 100.0},
    };
    for (const Case& k : cases) {
        const DepthCents got = stepDepthCents(at(k.note, *k.t), k.steps, *k.t, k.inScale);
        check(near(got.up, k.up) && near(got.down, k.down), std::string(k.what) + " reaches " + std::to_string(k.up) + " cents up and " +
              std::to_string(k.down) + " down (" + std::to_string(got.up) + ", " + std::to_string(got.down) + ")");
    }
    const TuningTable bp = makeEqualTable(13, c * std::log(3.0), every.data(), 0, 0);
    const DepthCents justAverage = averageStepDepthCents(1.f, just), bpAverage = averageStepDepthCents(2.f, bp);
    check(near(justAverage.up, 100.0) && near(justAverage.down, 100.0), "the average step in 5-limit just is 100 cents both ways");
    check(near(bpAverage.up, 2.0 * c * std::log(3.0) / 13.0) && bpAverage.down == bpAverage.up, "2 average steps of Bohlen-Pierce are 2 13ths of a tritave both ways");
}

// The depth on each side of the note (VibratoKnobs): with 112 cents up and 92 down, the sine at Offset 0 swings 112
// cents above the note and 92 below, and at +1 the square trills between the note and 112 above, at -1 92 below.
void testDepthEachSide() {
    hi::dsp::VibratoKnobs s = settings(5.f, 112.f, 0.f);
    s.depthDownCents = 92.f;
    hi::dsp::Vibrato v(noRandom);
    v.restart(0);
    const std::vector<float> out = run(v, 0, s, 2 * 9600);
    const float top = *std::max_element(out.begin(), out.end()), bottom = *std::min_element(out.begin(), out.end());
    check(std::fabs(top * 1200.f - 112.f) < 1e-3f && std::fabs(bottom * 1200.f + 92.f) < 1e-3f,
          "at Offset 0 the sine swings 112 cents up and 92 down (" + std::to_string(top * 1200.f) + ", " + std::to_string(bottom * 1200.f) + ")");
    s.wave = hi::dsp::Wave::Square;
    for (float offset : {1.f, -1.f}) {
        s.offset = offset;
        hi::dsp::Vibrato sq(noRandom);
        sq.restart(0);
        const std::vector<float> trill = run(sq, 0, s, 2 * 9600);
        const float other = offset > 0.f ? 112.f / 1200.f : -92.f / 1200.f;
        check(std::all_of(trill.begin(), trill.end(), [other](float x) { return x == 0.f || std::fabs(x - other) < 1e-7f; }) &&
              std::count(trill.begin(), trill.end(), 0.f) < (long)trill.size(),
              std::string("at Offset ") + (offset > 0.f ? "+1 the square trills to 112 cents up" : "-1 the square trills to 92 cents down"));
    }
}

} // namespace

namespace pqtests {
// Returns 0 when every vibrato test passes.
int run_vibrato_tests() {
    failures = 0;
    testSine();
    testRate();
    testDepth();
    testDelay();
    testRestart();
    testDelayChangeWhilePlaying();
    testHalfWidthIsPlain();
    testWidth();
    testWidthEnds();
    testOffset();
    testStartsOnNote();
    testSwell();
    testSwellChange();
    testDrift();
    testChangesKeepThePhase();
    testRateTaper();
    testDepthTaper();
    testStepDepth();
    testDepthEachSide();
    if (failures) std::fprintf(stderr, "Vibrato tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
