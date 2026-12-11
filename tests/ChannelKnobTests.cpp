// Each channel's knobs through the engine, hi::dsp::QuantaEngine (ChannelKnob): a new engine's knobs are a new module's
// and play its input's nearest note, each knob the engine reads sets only its own channel's output, and the vibrato is
// off at a Rate of 0, while raising the Rate from 0 restarts it (Vibrato in docs/design.md). The slew options' tests
// are in tests/SlewOptionsTests.cpp, and the module's own knobs are checked through the real module by module_check.
#include "../src/core/QuantaEngine.hpp"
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
            in.knob[c][Knob::Rate] = 5.f;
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
        {Knob::FallCurve, -0.5f, "FALL CURVE"}, {Knob::Rate, 7.f, "RATE"}, {Knob::Depth, 50.f, "DEPTH"},
        {Knob::Delay, 0.02f, "DELAY"},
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
    r.in.knob[0][Knob::Rate] = 5.f;
    bool restarted = true;
    moved = false;
    for (int i = 0; i < kRate / 10; ++i) {
        const float y = r.step(0.f);
        if (i < kRate / 50 - 10) restarted = restarted && y == 0.f;
        else moved = moved || y != 0.f;
    }
    check(restarted && moved, "its Rate raised from 0 restarts its 20 ms delay, then moves");
}

} // namespace

namespace pqtests {

// Returns 0 when every channel knob test passes.
int run_channel_knob_tests() {
    failures = 0;
    testDefaultsPlayAsANewModule();
    testEachKnobSetsOnlyItsChannel();
    testRateZeroIsOff();
    if (failures) std::fprintf(stderr, "Channel knob tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
