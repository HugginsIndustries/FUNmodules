// Unit tests for hi::dsp::Vibrato and the oscillator it runs on (Vibrato in docs/design.md): the sine against
// std::sin, the vibrato's rate, depth each way and onset delay, its restart when the note it follows changes, and
// that a delay set while it plays doesn't stop it. How the engine wires it, with strum holding the note, is checked
// through the real module by module_check.
#include "../src/core/Vibrato.hpp"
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
const double kTwoPi = 6.283185307179586;

hi::dsp::VibratoSettings settings(float rateHz, float depthCents, float delaySec) {
    hi::dsp::VibratoSettings s;
    s.on = true; s.rateHz = rateHz; s.depthCents = depthCents; s.delaySec = delaySec;
    return s;
}

// Channel c's next n samples of vibrato, in volts.
std::vector<float> run(hi::dsp::Vibrato& v, int c, const hi::dsp::VibratoSettings& s, int n) {
    std::vector<float> out((size_t)n);
    for (int i = 0; i < n; ++i) out[(size_t)i] = v.process(c, s, kDt);
    return out;
}

// The vibrato `samples` after its cycle started, as the depth times sin(2π × rate × time).
double expected(const hi::dsp::VibratoSettings& s, int samples) {
    return s.depthCents / 1200.0 * std::sin(kTwoPi * s.rateHz * samples * (double)kDt);
}

// The largest difference between `out` from sample `from` on and the vibrato whose cycle started at `from`.
double worstFromStart(const std::vector<float>& out, const hi::dsp::VibratoSettings& s, int from) {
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
        const hi::dsp::VibratoSettings s = settings(hz, 100.f, 0.f);
        hi::dsp::Vibrato v;
        v.restart(0);
        const std::vector<float> out = run(v, 0, s, (int)(48000.f / hz * 1.5f));
        check(worstFromStart(out, s, 0) < 1e-6, std::to_string(hz) + " Hz: the vibrato is the depth times sin(2π × rate × time)");
    }
    const hi::dsp::VibratoSettings s = settings(5.f, 100.f, 0.f);
    hi::dsp::Vibrato v;
    v.restart(0);
    const std::vector<float> out = run(v, 0, s, 9600);
    check(std::max_element(out.begin(), out.end()) - out.begin() == 2400, "5 Hz peaks 2,400 samples in");
}

// The vibrato moves the pitch by its depth each way: ±20 and ±100 cents, as volts at 1 V per octave.
void testDepth() {
    for (float cents : {20.f, 100.f}) {
        hi::dsp::Vibrato v;
        v.restart(0);
        const std::vector<float> out = run(v, 0, settings(5.f, cents, 0.f), 9600);
        const float top = *std::max_element(out.begin(), out.end()), bottom = *std::min_element(out.begin(), out.end());
        check(std::fabs(top - cents / 1200.f) < 1e-6f && std::fabs(bottom + cents / 1200.f) < 1e-6f,
              std::to_string(cents) + " cents: the vibrato moves the pitch that far up and down");
    }
    hi::dsp::Vibrato v;
    v.restart(0);
    const std::vector<float> out = run(v, 0, settings(5.f, 0.f, 0.f), 9600);
    check(firstMoving(out) < 0, "a depth of 0 moves nothing");
}

// The vibrato starts its delay after a restart: 0 for 0.25 s, 12,000 samples give or take one, then its cycle from
// its start, whose first sample is 0.
void testDelay() {
    const hi::dsp::VibratoSettings s = settings(5.f, 50.f, 0.25f);
    hi::dsp::Vibrato v;
    v.restart(0);
    const std::vector<float> out = run(v, 0, s, 30000);
    const int moving = firstMoving(out);
    check(moving >= 12000 && moving <= 12002, "a 0.25 s delay holds the vibrato at 0 for 12,000 samples (it moves at " +
          std::to_string(moving) + ")");
    check(moving > 0 && worstFromStart(out, s, moving - 1) < 1e-6, "after the delay the vibrato runs its cycle from its start");
}

// A new note restarts the vibrato's delay and cycle, on its channel only, and the same note again doesn't.
void testRestartAtNoteChange() {
    const hi::dsp::VibratoSettings s = settings(5.f, 50.f, 0.1f);
    hi::dsp::Vibrato v;
    const float c4 = 0.f, e4 = 4.f / 12.f;
    v.restart(0); v.restart(1);
    std::vector<float> ch0, ch1;
    for (int i = 0; i < 20000; ++i) {                  // C4 on both, past the delay
        v.follow(0, c4); v.follow(1, c4);
        ch0.push_back(v.process(0, s, kDt)); ch1.push_back(v.process(1, s, kDt));
    }
    const int onset = firstMoving(ch0) - 1;
    check(onset >= 4800 && onset <= 4801 && ch0.back() != 0.f, "C4's vibrato starts after its delay and runs");
    for (int i = 0; i < 20000; ++i) {                  // E4 on channel 0, C4 still on channel 1
        v.follow(0, e4); v.follow(1, c4);
        ch0.push_back(v.process(0, s, kDt)); ch1.push_back(v.process(1, s, kDt));
    }
    const std::vector<float> afterChange(ch0.begin() + 20000, ch0.end());
    const int restartOnset = firstMoving(afterChange) - 1;
    check(restartOnset >= 4800 && restartOnset <= 4801, "E4 restarts channel 0's delay: 0 for 0.1 s from the change");
    check(worstFromStart(afterChange, s, restartOnset) < 1e-6, "then channel 0 runs its cycle from its start");
    check(worstFromStart(ch1, s, onset) < 1e-6, "channel 1, on the same note, runs on without a restart");
}

// A vibrato that has started keeps running when a longer delay is set while it plays, and the next note waits for it.
void testDelayChangeWhilePlaying() {
    hi::dsp::VibratoSettings s = settings(5.f, 50.f, 0.f);
    hi::dsp::Vibrato v;
    v.restart(0);
    std::vector<float> out = run(v, 0, s, 4800);
    s.delaySec = 1.f;
    const std::vector<float> more = run(v, 0, s, 4800);
    out.insert(out.end(), more.begin(), more.end());
    check(worstFromStart(out, s, 0) < 1e-6, "a delay set while the vibrato plays doesn't stop it");
    v.follow(0, 0.f);
    v.follow(0, 1.f);
    const std::vector<float> next = run(v, 0, s, 48100);
    const int moving = firstMoving(next);
    check(moving >= 48000 && moving <= 48002, "the next note waits for the new delay, 1 s");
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
    testRestartAtNoteChange();
    testDelayChangeWhilePlaying();
    if (failures) std::fprintf(stderr, "Vibrato tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
