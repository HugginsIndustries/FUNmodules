// Each channel's knobs through the engine, hi::dsp::QuantaEngine (ChannelKnob): a new engine's knobs are a new module's
// and play its input's nearest note, each knob the engine reads sets only its own channel's output, and the vibrato is
// off at a Rate of 0, while raising the Rate from 0 restarts it (Vibrato in docs/design.md). Each channel's CV, which
// the engine adds to its knobs, moves each knob of that channel alone as turning it there would, stopping at its ends
// and snapping as the knob does (MOD inputs). The slew options' tests are in tests/SlewOptionsTests.cpp, and the
// module's own knobs and jacks, MOD ALL's CV added to each channel's included, are checked through the real module by
// module_check.
#include "../src/core/QuantaEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Channel knob test failed: %s\n", what.c_str()); ++failures; }
}

const int kRate = 48000;
const int kChannels = 8;
const std::vector<uint8_t> kMajor = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
using Knob = hi::dsp::ChannelKnob;

float noRandom() { return 0.f; }

// Each channel's output on every sample of a run.
typedef std::vector<float> Trace;

// An engine of 8 channels on 12-EDO C major, every channel's rise and fall TIME knobs at 50 ms and its vibrato at 5 Hz,
// so each knob the engine reads changes what a channel plays.
struct Rig {
    hi::dsp::QuantaSettings s;
    hi::dsp::QuantizerTables tables;
    hi::dsp::QuantaEngine engine{noRandom, kChannels};
    hi::dsp::QuantaEngine::Inputs in;
    hi::dsp::QuantaEngine::Outputs out;

    Rig() : tables(hi::dsp::quantizerTables(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0))) {
        in.autoWidth = kChannels;
        in.sampleTime = 1.f / (float)kRate;
        in.sampleRate = (float)kRate;
        for (int c = 0; c < kChannels; ++c) {
            in.knob[c][Knob::RiseTime] = in.knob[c][Knob::FallTime] = hi::dsp::glide::secToKnob(0.05f);
            in.knob[c][Knob::Rate] = hi::dsp::rateHzTurn(5.f);
        }
    }
    // One sample with every channel's input at v; returns channel c's output.
    float step(float v, int c = 0) {
        for (int k = 0; k < kChannels; ++k) in.in[k] = v;
        engine.process(s, tables, in, out);
        return out.volts[c];
    }
    // Every channel's output over 300 ms: an input 30 cents above C4 for 50 ms, 30 cents above E4 for 100 ms, then
    // back, so each channel glides up and down between notes its strength blends with its input.
    std::vector<Trace> run() {
        std::vector<Trace> traces(kChannels);
        for (int i = 0; i < kRate * 3 / 10; ++i) {
            const float v = (i < kRate / 20 || i >= kRate * 3 / 20 ? 0.3f : 4.3f) / 12.f;
            step(v);
            for (int c = 0; c < kChannels; ++c) traces[c].push_back(out.volts[c]);
        }
        return traces;
    }
};

// A new engine's knobs are each knob's default, and it plays its input's nearest note at once, with no glide, detune or
// vibrato, as a new module does.
void testDefaultsPlayAsANewModule() {
    const hi::dsp::QuantaEngine::Inputs in;
    bool defaults = true;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c)
        for (int k = 0; k < Knob::Count; ++k) defaults = defaults && in.knob[c][k] == Knob::defaultValue(k);
    check(defaults, "every channel's knobs start at their defaults");
    hi::dsp::QuantaSettings s;
    const hi::dsp::QuantizerTables tables = hi::dsp::quantizerTables(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0));
    hi::dsp::QuantaEngine engine{noRandom, kChannels};
    hi::dsp::QuantaEngine::Inputs played;
    played.autoWidth = kChannels;
    hi::dsp::QuantaEngine::Outputs out;
    bool nearest = true;
    for (int i = 0; i < kRate / 10; ++i) {
        for (int c = 0; c < kChannels; ++c) played.in[c] = (i < kRate / 20 ? 0.3f : 4.3f) / 12.f;
        engine.process(s, tables, played, out);
        for (int c = 0; c < kChannels; ++c) nearest = nearest && out.volts[c] == (i < kRate / 20 ? 0.f : 4.f / 12.f);
    }
    check(nearest, "a new engine plays each input's nearest note on every sample, C4 and then E4");
}

// Each knob the engine reads, moved on channel 3 alone, changes channel 3's output and leaves every other channel's as
// it was, on every sample.
void testEachKnobSetsOnlyItsChannel() {
    Rig base;
    const std::vector<Trace> want = base.run();
    struct Case { int knob; float value; const char* name; };
    const Case cases[] = {
        {Knob::Step, 0.25f, "STEP"}, {Knob::Octave, 1.f, "OCTAVE"}, {Knob::Strength, 0.5f, "STRENGTH"},
        {Knob::Detune, 25.f, "DETUNE"}, {Knob::RiseTime, hi::dsp::glide::secToKnob(0.2f), "RISE TIME"},
        {Knob::RiseCurve, 0.5f, "RISE CURVE"}, {Knob::FallTime, hi::dsp::glide::secToKnob(0.2f), "FALL TIME"},
        {Knob::FallCurve, -0.5f, "FALL CURVE"}, {Knob::Rate, hi::dsp::rateHzTurn(7.f), "RATE"}, {Knob::Depth, 0.5f, "DEPTH"},
        {Knob::Delay, 0.02f, "DELAY"}, {Knob::Offset, 0.5f, "OFFSET"}, {Knob::Swell, 0.05f, "SWELL"},
        {Knob::Wave, 1.f, "WAVE"}, {Knob::Width, 0.3f, "WIDTH"}, {Knob::Drift, 0.3f, "DRIFT"},
    };
    for (const Case& k : cases) {
        Rig r;
        r.in.knob[2][k.knob] = k.value;
        const std::vector<Trace> got = r.run();
        check(got[2] != want[2], std::string(k.name) + " moves channel 3's output");
        bool othersSame = true;
        for (int c = 0; c < kChannels; ++c) if (c != 2) othersSame = othersSame && got[c] == want[c];
        check(othersSame, std::string(k.name) + " on channel 3 leaves every other channel's output as it was");
    }
}

// The vibrato is off at a Rate of 0, and raising the Rate from 0 restarts it, its delay included: on C4 with a 20 ms
// delay, channel 1 at 0 Hz plays C4 exactly throughout, and at 5 Hz plays C4 for its delay, then moves; its Rate dropped
// to 0 plays C4 at once, and raised back to 5 Hz plays C4 for another 20 ms before it moves again.
void testRateZeroIsOff() {
    Rig off;
    off.in.knob[0][Knob::Rate] = 0.f;
    bool still = true;
    for (int i = 0; i < kRate / 5; ++i) still = still && off.step(0.f) == 0.f;
    check(still, "at a Rate of 0 the channel plays C4 exactly");

    Rig r;
    r.in.knob[0][Knob::Delay] = 0.02f;
    bool delayed = true, moved = false;
    for (int i = 0; i < kRate / 10; ++i) {
        const float y = r.step(0.f);
        if (i < kRate / 50 - 10) delayed = delayed && y == 0.f;
        else moved = moved || y != 0.f;
    }
    check(delayed && moved, "at 5 Hz the vibrato waits for its 20 ms delay, then moves");
    r.in.knob[0][Knob::Rate] = 0.f;
    bool stopped = true;
    for (int i = 0; i < kRate / 100; ++i) stopped = stopped && r.step(0.f) == 0.f;
    check(stopped, "its Rate dropped to 0 plays C4 at once");
    r.in.knob[0][Knob::Rate] = hi::dsp::rateHzTurn(5.f);
    bool restarted = true;
    moved = false;
    for (int i = 0; i < kRate / 10; ++i) {
        const float y = r.step(0.f);
        if (i < kRate / 50 - 10) restarted = restarted && y == 0.f;
        else moved = moved || y != 0.f;
    }
    check(restarted && moved, "its Rate raised from 0 restarts its 20 ms delay, then moves");
}

// Channel c's wobble around `note`, in cents, over `samples` samples of every input held at `in`, on `tables`: its
// highest and lowest output above and below the note.
struct Span { double up = 0.0, down = 0.0; };
Span spanAround(Rig& r, const hi::dsp::QuantizerTables& tables, float in, float note, int samples, int c = 0) {
    Span s;
    for (int i = 0; i < samples; ++i) {
        for (int k = 0; k < kChannels; ++k) r.in.in[k] = in;
        r.engine.process(r.s, tables, r.in, r.out);
        const double cents = ((double)r.out.volts[c] - (double)note) * 1200.0;
        s.up = std::max(s.up, cents);
        s.down = std::max(s.down, -cents);
    }
    return s;
}

// Depth in steps through the engine (Vibrato in docs/design.md): channel 1's DEPTH at 1 step, at 5 Hz, wobbles 100
// cents each way on C4 in C major; with Steps stay in scale 200 up and 100 down on C, and, as its note changes to E,
// 100 up and 200 down; at 0% strength, playing no note, the average step, 100 each way, and 200 at 2 steps. Back at
// 100% with Steps stay in scale off, 100 each way on E4, and once the tuning changes to 24-EDO, the note the same, 50
// each way. Off, its DEPTH plays its cents.
void testDepthInSteps() {
    auto near = [](const Span& s, double up, double down) { return std::fabs(s.up - up) < 0.05 && std::fabs(s.down - down) < 0.05; };
    auto text = [](const Span& s) { return " (" + std::to_string(s.up) + " up, " + std::to_string(s.down) + " down)"; };
    const float c4 = 0.f, e4 = 4.f / 12.f;
    Rig r;
    r.in.knob[0][Knob::Depth] = hi::dsp::depthStepsTurn(1.f);
    r.s.channels[0].depthInSteps = true;
    Span s = spanAround(r, r.tables, c4, c4, kRate / 2);
    check(near(s, 100.0, 100.0), "1 step on C4 in 12-EDO wobbles 100 cents each way" + text(s));
    r.s.channels[0].stepsInScale = true;
    s = spanAround(r, r.tables, c4, c4, kRate / 2);
    check(near(s, 200.0, 100.0), "with Steps stay in scale, 1 step on C4 in C major wobbles 200 cents up and 100 down" + text(s));
    spanAround(r, r.tables, e4, e4, kRate / 5);                          // past E4's glide in
    s = spanAround(r, r.tables, e4, e4, kRate / 2);
    check(near(s, 100.0, 200.0), "and on E4, its note changed, 100 cents up and 200 down" + text(s));
    r.in.knob[0][Knob::Strength] = 0.f;
    s = spanAround(r, r.tables, e4, e4, kRate / 2);
    check(near(s, 100.0, 100.0), "at 0% strength, playing no note, the average step, 100 cents each way" + text(s));
    r.in.knob[0][Knob::Depth] = hi::dsp::depthStepsTurn(2.f);
    s = spanAround(r, r.tables, e4, e4, kRate / 2);
    check(near(s, 200.0, 200.0), "and its DEPTH turned to 2 steps, 200 cents each way" + text(s));
    r.in.knob[0][Knob::Depth] = hi::dsp::depthStepsTurn(1.f);
    r.in.knob[0][Knob::Strength] = 1.f;
    r.s.channels[0].stepsInScale = false;
    s = spanAround(r, r.tables, e4, e4, kRate / 2);
    check(near(s, 100.0, 100.0), "back at 100% with Steps stay in scale off, 1 step on E4 wobbles 100 cents each way" + text(s));
    const std::vector<uint8_t> every;
    const hi::dsp::QuantizerTables quarter = hi::dsp::quantizerTables(hi::dsp::makeEqualTable(24, 1200.0, every.data(), 0, 0));
    spanAround(r, quarter, e4, e4, kRate / 5);
    s = spanAround(r, quarter, e4, e4, kRate / 2);
    check(near(s, 50.0, 50.0), "after a change to 24-EDO, 1 step wobbles 50 cents each way" + text(s));
    r.s.channels[0].depthInSteps = false;
    s = spanAround(r, quarter, e4, e4, kRate / 2);
    const double cents = hi::dsp::depthKnobCents(hi::dsp::depthStepsTurn(1.f));
    check(near(s, cents, cents), "with Depth in steps off, the same knob plays its " + std::to_string(cents) + " cents each way" + text(s));
}

// Depth in steps through a strum start delay (Vibrato in docs/design.md): with a 400 ms Up strum, channel 2 holds C4
// for its delay as its input moves to E4, and its DEPTH at 1 step of C major's scale keeps C4's span, 200 cents up and
// 100 down, through the delay, the note it plays; once the delay ends and it moves to E4, E4's, 100 up and 200 down.
void testDepthInStepsThroughStrum() {
    auto near = [](const Span& s, double up, double down) { return std::fabs(s.up - up) < 0.05 && std::fabs(s.down - down) < 0.05; };
    auto text = [](const Span& s) { return " (" + std::to_string(s.up) + " up, " + std::to_string(s.down) + " down)"; };
    const float c4 = 0.f, e4 = 4.f / 12.f;
    const int c = 1;                                                    // an Up strum delays channel 2 by one spread
    Rig r;
    r.in.knob[c][Knob::Depth] = hi::dsp::depthStepsTurn(1.f);
    r.s.channels[c].depthInSteps = r.s.channels[c].stepsInScale = true;
    spanAround(r, r.tables, c4, c4, kRate / 5, c);                      // settled on C4
    r.s.strum.enabled = true; r.s.strum.direction = 0; r.s.strum.spreadMs = 400.f;
    Span s = spanAround(r, r.tables, e4, c4, kRate * 3 / 10, c);        // 300 ms of the 400 ms delay
    check(near(s, 200.0, 100.0), "during channel 2's strum delay, 1 scale step keeps C4's span, 200 cents up and 100 down" + text(s));
    spanAround(r, r.tables, e4, e4, kRate / 5, c);                      // past the delay and the glide to E4
    s = spanAround(r, r.tables, e4, e4, kRate / 2, c);
    check(near(s, 100.0, 200.0), "once the delay ends, E4's span, 100 cents up and 200 down" + text(s));
}

// RATE at its end, 1 kHz, through the engine at 48 kHz (Vibrato in docs/design.md): channel 1's wobble around C4, a
// sine of 20 cents, crosses the note upward once each 48 samples, 100 times in 4,800 samples, and each whole cycle
// between two crossings reaches within a cent of its depth both ways, so it plays at audio rates.
void testRateAtItsEnd() {
    Rig r;
    r.in.knob[0][Knob::Rate] = 1.f;
    for (int i = 0; i < kRate / 10; ++i) r.step(0.f);                  // settled on C4, past any delay
    int crossings = 0, first = -1, last = -1;
    double up = 0.0, down = 0.0;                                        // the cycle under way's highest and lowest
    double leastUp = 1e9, leastDown = 1e9;                              // the shallowest whole cycle's, each way
    float before = r.step(0.f);
    for (int i = 0; i < 4800; ++i) {
        const float y = r.step(0.f);
        if (before < 0.f && y >= 0.f) {
            if (crossings > 0) { leastUp = std::min(leastUp, up); leastDown = std::min(leastDown, down); }
            up = down = 0.0;
            ++crossings;
            if (first < 0) first = i;
            last = i;
        }
        up = std::max(up, (double)y * 1200.0);
        down = std::max(down, -(double)y * 1200.0);
        before = y;
    }
    check(crossings >= 99 && crossings <= 101 && last - first == 48 * (crossings - 1),
          "a RATE at its end, 1 kHz, crosses the note upward once each 48 samples: " + std::to_string(crossings) + " times, " +
          std::to_string(first) + " to " + std::to_string(last));
    check(leastUp > 19.0 && leastUp < 21.0 && leastDown > 19.0 && leastDown < 21.0,
          "and each whole cycle reaches its 20 cents both ways (the shallowest: " + std::to_string(leastUp) + " up, " +
          std::to_string(leastDown) + " down)");
}

// Two runs' traces the same within `tol` volts on every sample, for a knob value the engine works out with a rounding
// that may differ from the test's by an ulp, such as under fused multiply-adds.
bool sameWithin(const Trace& a, const Trace& b, float tol) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (std::fabs(a[i] - b[i]) > tol) return false;
    return true;
}

// One knob's CV for the MOD tests: knob `knob`, from its setting in a Rig, moved by `volts`, which plays it at `played`,
// 10 V its full travel (MOD inputs in docs/design.md). A delay ends between samples, so an ulp of rounding doesn't move
// its onset by a sample.
struct ModCase { int knob; float volts; float played; const char* name; };

// Each knob's CV on channel 3 moves only that knob of channel 3, a tenth of its travel a volt, changing what it plays,
// and plays as the knob turned there would, while every other channel plays as it did, on every sample; the engine
// reports the value it played (QuantaEngine::playedKnob), and each other channel's knob at its setting.
void testModMovesItsChannelsKnob() {
    Rig base;
    const std::vector<Trace> want = base.run();
    const float time = hi::dsp::glide::secToKnob(0.05f), rate = hi::dsp::rateHzTurn(5.f);
    const float depth = Knob::defaultValue(Knob::Depth);
    const ModCase cases[] = {
        {Knob::Step, 2.5f, 0.5f, "STEP"}, {Knob::Octave, 2.f, 2.f, "OCTAVE"}, {Knob::Strength, -5.f, 0.5f, "STRENGTH"},
        {Knob::Detune, 2.5f, 50.f, "DETUNE"}, {Knob::RiseTime, 1.f, time + 0.1f, "RISE TIME"},
        {Knob::RiseCurve, 2.5f, 0.5f, "RISE CURVE"}, {Knob::FallTime, 1.f, time + 0.1f, "FALL TIME"},
        {Knob::FallCurve, -2.5f, -0.5f, "FALL CURVE"}, {Knob::Rate, 1.f, rate + 0.1f, "RATE"},
        {Knob::Depth, 2.f, depth + 0.2f, "DEPTH"}, {Knob::Offset, 2.5f, 0.5f, "OFFSET"}, {Knob::Delay, 0.1005f, 0.0201f, "DELAY"},
        {Knob::Swell, 0.25f, 0.05f, "SWELL"}, {Knob::Wave, 5.f, 1.f, "WAVE"}, {Knob::Width, -2.f, 0.3f, "WIDTH"},
        {Knob::Drift, 6.f, 0.3f, "DRIFT"},
    };
    for (const ModCase& k : cases) {
        Rig turned;
        turned.in.knob[2][k.knob] = k.played;
        const std::vector<Trace> turnedTraces = turned.run();
        Rig r;
        r.in.knobCvPatched = true;
        r.in.knobCv[2][k.knob] = k.volts;
        const std::vector<Trace> got = r.run();
        check(r.engine.modulated() && std::fabs(r.engine.playedKnob(2, k.knob) - k.played) < 1e-6f,
              std::string(k.name) + "'s CV on channel 3 plays it at " + std::to_string(k.played) + ", not " +
              std::to_string(r.engine.playedKnob(2, k.knob)));
        check(got[2] != want[2], std::string(k.name) + "'s CV changes what channel 3 plays");
        check(sameWithin(got[2], turnedTraces[2], 1e-5f),
              std::string(k.name) + "'s CV plays channel 3 as its knob turned there");
        bool othersSame = true, othersAtSetting = true;
        for (int c = 0; c < kChannels; ++c) {
            if (c == 2) continue;
            othersSame = othersSame && got[c] == want[c];
            othersAtSetting = othersAtSetting && r.engine.playedKnob(c, k.knob) == r.in.knob[c][k.knob];
        }
        check(othersSame && othersAtSetting,
              std::string(k.name) + "'s CV on channel 3 leaves every other channel as it was");
    }
}

// CV on every channel at once moves each channel's knob by its own CV: DETUNE's +2.5 V on every channel but channel
// 3, and +3.5 V there, as MOD ALL's +2.5 V and MOD 3's +1 V give it, plays every channel 50 cents up and channel 3 70
// cents up, each as its knob turned there would.
void testCvOnEveryChannel() {
    Rig turned;
    for (int c = 0; c < kChannels; ++c) turned.in.knob[c][Knob::Detune] = c == 2 ? 70.f : 50.f;
    const std::vector<Trace> want = turned.run();
    Rig r;
    r.in.knobCvPatched = true;
    for (int c = 0; c < kChannels; ++c) r.in.knobCv[c][Knob::Detune] = c == 2 ? 3.5f : 2.5f;
    const std::vector<Trace> got = r.run();
    bool knobs = true, played = true;
    for (int c = 0; c < kChannels; ++c) {
        knobs = knobs && std::fabs(r.engine.playedKnob(c, Knob::Detune) - (c == 2 ? 70.f : 50.f)) < 1e-4f;
        played = played && sameWithin(got[c], want[c], 1e-6f);
    }
    check(knobs, "DETUNE's +2.5 V on every channel plays it at 50 cents, and +3.5 V on channel 3 at 70");
    check(played, "and every channel plays as its DETUNE turned there");
}

// With Depth in steps, CV moves DEPTH's steps as its knob turned there would, each depth worked out afresh as the
// value played moves: DEPTH at 1 step on C4, with the CV that turns it to 2 steps, wobbles 200 cents each way, and with
// the CV back at 0 V, 100 cents again.
void testCvMovesDepthInSteps() {
    auto near = [](const Span& s, double cents) { return std::fabs(s.up - cents) < 0.05 && std::fabs(s.down - cents) < 0.05; };
    auto text = [](const Span& s) { return " (" + std::to_string(s.up) + " up, " + std::to_string(s.down) + " down)"; };
    Rig r;
    r.s.channels[0].depthInSteps = true;
    r.in.knob[0][Knob::Depth] = hi::dsp::depthStepsTurn(1.f);
    r.in.knobCvPatched = true;
    r.in.knobCv[0][Knob::Depth] = (hi::dsp::depthStepsTurn(2.f) - hi::dsp::depthStepsTurn(1.f)) * 10.f;
    Span s = spanAround(r, r.tables, 0.f, 0.f, kRate / 2);
    check(near(s, 200.0), "DEPTH at 1 step with CV turning it to 2 wobbles 200 cents each way" + text(s));
    r.in.knobCv[0][Knob::Depth] = 0.f;
    s = spanAround(r, r.tables, 0.f, 0.f, kRate / 2);
    check(near(s, 100.0), "with its CV back at 0 V, 100 cents each way" + text(s));
}

// A knob's CV stops at its ends, playing as the knob at its end: STRENGTH at 100% pushed up stays at 100%, OCTAVE at
// -4 pushed 3 down plays -5, and DRIFT pushed past its 50% plays 50%. A WAVE and an OCTAVE moved between their places
// snap as the knobs do, and the engine reports the place they play: WAVE at 0.8 plays the triangle, as WAVE at 1, and
// OCTAVE at 0.6 plays 1 up.
void testModStopsAtTheEndsAndSnaps() {
    struct Case { int knob; float setting; float volts; float plays; const char* what; };
    const Case cases[] = {
        {Knob::Strength, 1.f, 3.f, 1.f, "STRENGTH at 100% pushed up stays at 100%"},
        {Knob::Octave, -4.f, -3.f, -5.f, "OCTAVE at -4 pushed 3 down plays -5"},
        {Knob::Drift, 0.f, 20.f, 0.5f, "DRIFT pushed past its end plays 50%"},
        {Knob::Wave, 0.f, 4.f, 1.f, "WAVE moved to 0.8 plays the triangle, as WAVE at 1"},
        {Knob::Octave, 0.f, 0.6f, 1.f, "OCTAVE moved to 0.6 plays 1 up"},
    };
    for (const Case& k : cases) {
        Rig turned;
        turned.in.knob[0][k.knob] = k.plays;
        const std::vector<Trace> want = turned.run();
        Rig r;
        r.in.knob[0][k.knob] = k.setting;
        r.in.knobCvPatched = true;
        r.in.knobCv[0][k.knob] = k.volts;
        const std::vector<Trace> got = r.run();
        check(std::fabs(r.engine.playedKnob(0, k.knob) - k.plays) < 1e-5f && got[0] == want[0], k.what);
    }
}

// CV is added only while the module has it (Inputs::knobCvPatched): unpatched, voltages left in the CV arrays move
// nothing, and patched with every voltage at 0 V, every channel plays as unpatched, on every sample.
void testModOnlyWhilePatched() {
    Rig base;
    const std::vector<Trace> want = base.run();
    Rig unpatched;
    for (int c = 0; c < kChannels; ++c) for (int k = 0; k < Knob::Count; ++k) unpatched.in.knobCv[c][k] = 1.f;
    check(unpatched.run() == want && !unpatched.engine.modulated(), "with no CV patched, CV voltages move no knob");
    Rig zero;
    zero.in.knobCvPatched = true;
    check(zero.run() == want && zero.engine.modulated(), "with CV patched at 0 V, every channel plays as unpatched");
}

// A Rate that CV raises from 0 restarts the vibrato, as its knob raised from 0 does (Vibrato in docs/design.md): on
// C4 with a 20 ms delay and its Rate knob at 0, channel 1 plays C4 exactly with its CV at 0 V; with RATE's CV raised to
// 5 Hz it plays C4 for its delay, then moves; dropped to 0 V it plays C4 at once; raised again it plays C4 for another
// 20 ms before it moves.
void testModRaisingRateRestarts() {
    Rig r;
    r.in.knobCvPatched = true;
    r.in.knob[0][Knob::Rate] = 0.f;
    r.in.knob[0][Knob::Delay] = 0.02f;
    const float fiveHz = hi::dsp::rateHzTurn(5.f) * 10.f;               // the volts that move RATE's turn to 5 Hz
    bool still = true;
    for (int i = 0; i < kRate / 10; ++i) still = still && r.step(0.f) == 0.f;
    check(still, "at a Rate of 0 with its CV at 0 V the channel plays C4 exactly");
    for (int round = 0; round < 2; ++round) {
        r.in.knobCv[0][Knob::Rate] = fiveHz;
        bool delayed = true, moved = false;
        for (int i = 0; i < kRate / 10; ++i) {
            const float y = r.step(0.f);
            if (i < kRate / 50 - 10) delayed = delayed && y == 0.f;
            else moved = moved || y != 0.f;
        }
        check(delayed && moved, round ? "RATE's CV raised from 0 again restarts its 20 ms delay, then moves"
                                      : "RATE's CV raised to 5 Hz waits for its 20 ms delay, then moves");
        r.in.knobCv[0][Knob::Rate] = 0.f;
        bool stopped = true;
        for (int i = 0; i < kRate / 100; ++i) stopped = stopped && r.step(0.f) == 0.f;
        check(stopped, "RATE's CV dropped to 0 V plays C4 at once");
    }
}

} // namespace

namespace pqtests {

// Returns 0 when every channel knob test passes.
int run_channel_knob_tests() {
    failures = 0;
    testDefaultsPlayAsANewModule();
    testEachKnobSetsOnlyItsChannel();
    testRateZeroIsOff();
    testDepthInSteps();
    testDepthInStepsThroughStrum();
    testRateAtItsEnd();
    testModMovesItsChannelsKnob();
    testCvOnEveryChannel();
    testCvMovesDepthInSteps();
    testModStopsAtTheEndsAndSnaps();
    testModOnlyWhilePatched();
    testModRaisingRateRestarts();
    if (failures) std::fprintf(stderr, "Channel knob tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
