// Tests of the change gates' core pieces (Change gates in docs/design.md): the gate, hi::dsp::Gate, as long as its length
// at every sample rate, never shorter and at most a sample longer; a fire while it's high dropping it for 1 ms and then
// raising it for a whole length, one after it has fallen raising it at once, and one during the drop keeping the drop;
// a reset ending it; and a length changed while it's high; and the engine's report of each channel's note changes,
// Outputs::noteChanged, on the sample the output moves for a step, each note of a glide and the end of a strum delay,
// never for a held note, a channel at 0% or one past the width, once for a channel joining the count, with a fade and
// without, and never at the module's start or after Initialize. How the module writes the gates to CHANGE 1-8 and
// CHANGES is checked through the real module by module_check.
#include "../src/core/QuantaEngine.hpp"
#include "../src/core/Gate.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Change gate test failed: %s\n", what.c_str()); ++failures; }
}

const int kRate = 48000;
const float kDt = 1.f / (float)kRate;
const std::vector<uint8_t> kMajor = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
const float kC4 = 0.f, kE4 = 4.f / 12.f, kG4 = 7.f / 12.f, kC5 = 1.f;

float noRandom() { return 0.f; }

// The samples in a row gate `g` reads `high` at `rate`, for a gate `sec` long, up to 10 s of them.
int run(hi::dsp::Gate& g, bool high, int rate, float sec) {
    int n = 0;
    while (g.process(1.f / (float)rate, sec) == high && n < 10 * rate) ++n;
    return n;
}

// Whether n samples at `rate` last `sec`: never shorter, at most a sample longer, within a thousandth of a sample, as a
// float length and sample time round.
bool lasts(int n, int rate, double sec) { return n >= sec * rate - 1e-3 && n - 1 < sec * rate + 1e-3; }

// A gate fired once lasts its length at every sample rate, in whole samples, never shorter and at most a sample longer,
// as its double count of time rounds: 1 ms, a trigger's length, and 200 ms, a new channel's, at 44.1, 48, 96 and 192 kHz.
void testGateLength() {
    for (int rate : {44100, 48000, 96000, 192000})
        for (float sec : {1e-3f, 0.2f}) {
            hi::dsp::Gate g;
            g.fire();
            const int n = run(g, true, rate, sec);
            check(lasts(n, rate, sec), "a " + std::to_string(sec * 1000.f) + " ms gate at " + std::to_string(rate) + " Hz lasts its length: " +
                  std::to_string(n) + " samples");
            check(!g.process(1.f / (float)rate, sec), "and then stays low");
        }
}

// A fire while the gate is high drops it for 1 ms, then raises it for a whole length from there, so an envelope restarts
// on it; a fire once it has fallen raises it on the next sample; and a fire during the drop keeps the drop, then a whole
// length follows it.
void testRetrigger() {
    const float sec = 0.2f;
    hi::dsp::Gate g;
    g.fire();
    for (int i = 0; i < 4800; ++i) g.process(kDt, sec);           // 100 ms in
    g.fire();
    const int low = run(g, false, kRate, sec);
    const int high = run(g, true, kRate, sec) + 1;                // run() took the first high sample to end the drop
    check(lasts(low, kRate, 1e-3), "a fire while high drops the gate for 1 ms: " + std::to_string(low) + " samples");
    check(lasts(high, kRate, sec), "then raises it for a whole 200 ms: " + std::to_string(high) + " samples");

    hi::dsp::Gate after;
    after.fire();
    run(after, true, kRate, 1e-3f);                                // until it falls
    for (int i = 0; i < 10; ++i) after.process(kDt, 1e-3f);
    after.fire();
    check(after.process(kDt, 1e-3f), "a fire once the gate has fallen raises it on the next sample");

    hi::dsp::Gate gap;
    gap.fire();
    for (int i = 0; i < 100; ++i) gap.process(kDt, sec);
    gap.fire();
    for (int i = 0; i < 20; ++i) gap.process(kDt, sec);           // 20 samples into the drop
    gap.fire();
    const int rest = run(gap, false, kRate, sec);
    const int whole = run(gap, true, kRate, sec) + 1;
    check(lasts(20 + rest, kRate, 1e-3), "a fire during the drop keeps it 1 ms long: " + std::to_string(20 + rest) + " samples");
    check(lasts(whole, kRate, sec), "and a whole 200 ms follows it: " + std::to_string(whole) + " samples");
}

// A reset ends the gate at once, high or in its drop, and a fire after it raises the gate on the next sample.
void testReset() {
    hi::dsp::Gate g;
    g.fire();
    for (int i = 0; i < 10; ++i) g.process(kDt, 0.2f);
    g.reset();
    check(!g.process(kDt, 0.2f), "a reset ends a high gate at once");
    g.fire();
    g.process(kDt, 0.2f);
    g.fire();                                                      // in its drop
    g.reset();
    g.fire();
    check(g.process(kDt, 0.2f), "a reset ends the drop too, so the next fire rises at once");
}

// The length is read on every sample against the time since the rise: shortened to 50 ms 100 ms into a 200 ms gate,
// the gate falls on the next sample; lengthened to 300 ms there, it stays high until 300 ms from its rise.
void testLengthChangedWhileHigh() {
    hi::dsp::Gate shorter;
    shorter.fire();
    for (int i = 0; i < 4800; ++i) shorter.process(kDt, 0.2f);
    check(!shorter.process(kDt, 0.05f), "a length shortened below the time since the rise ends the gate at once");
    hi::dsp::Gate longer;
    longer.fire();
    for (int i = 0; i < 4800; ++i) longer.process(kDt, 0.2f);
    const int more = run(longer, true, kRate, 0.3f);
    check(lasts(4800 + more, kRate, 0.3), "a length raised to 300 ms keeps the gate high to 300 ms from its rise: " +
          std::to_string(4800 + more) + " samples");
}

// An engine on 12-EDO C major, Nearest, stickiness 5 cents, Slew → Quantize with no glide, on `channels` channels.
struct Rig {
    hi::dsp::QuantaSettings s;
    hi::dsp::QuantizerTables tables;
    hi::dsp::QuantaEngine engine{noRandom, 8};
    hi::dsp::QuantaEngine::Inputs in;
    hi::dsp::QuantaEngine::Outputs out;

    explicit Rig(int channels = 1) : tables(hi::dsp::quantizerTables(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0))) {
        s.quantizer.roundMode = 1;
        in.autoWidth = channels;
        in.sampleTime = 1.f / (float)kRate;
        in.sampleRate = (float)kRate;
    }
    // Each channel's rise and fall at `sec` an octave, Constant time off both ways, so a glide follows its target.
    void glide(float sec) {
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            in.knob[c][hi::dsp::ChannelKnob::RiseTime] = in.knob[c][hi::dsp::ChannelKnob::FallTime] = hi::dsp::glide::secToKnob(sec);
            s.channels[c].constantTime[hi::dsp::kRise] = s.channels[c].constantTime[hi::dsp::kFall] = false;
        }
    }
    // Channel c's quantize strength, its STRENGTH knob.
    void strength(int c, float v) { in.knob[c][hi::dsp::ChannelKnob::Strength] = v; }
    // One sample with every channel's input at v.
    void step(float v) {
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) in.in[c] = v;
        engine.process(s, tables, in, out);
    }
    // n samples with every channel's input at v; returns how many flagged channel c's note change.
    int flagsOver(int n, float v, int c = 0) {
        int flags = 0;
        for (int i = 0; i < n; ++i) { step(v); flags += out.noteChanged[c] ? 1 : 0; }
        return flags;
    }
};

// A step from C4 to E4 flags one note change, on the sample the output plays E4, and a held note flags none, the flag
// cleared on the next call. The module's start flags none.
void testStepAndHold() {
    Rig r;
    r.step(kC4);
    check(!r.out.noteChanged[0], "the module's first sample flags no note change");
    check(r.flagsOver(1000, kC4) == 0, "a held C4 flags no note change");
    r.step(kE4);
    check(r.out.noteChanged[0] && r.engine.lastOut(0) == kE4, "a step to E4 flags a note change on the sample the output plays E4");
    r.step(kE4);
    check(!r.out.noteChanged[0], "the flag is cleared on the next sample");
    check(r.flagsOver(1000, kE4) == 0, "a held E4 flags no note change");
}

// A Slew → Quantize glide flags each note it steps through, on the sample the output plays it, and nothing else: from
// C4 to C5 at 100 ms an octave, the 7 notes of C major after C4, and with Every note on the 12 semitones.
void testGlideFlagsEachNote() {
    for (bool every : {false, true}) {
        Rig r;
        r.glide(0.1f);
        for (hi::dsp::ChannelSettings& c : r.s.channels) c.everyNote[hi::dsp::kRise] = c.everyNote[hi::dsp::kFall] = every;
        r.flagsOver(4800, kC4);
        float prev = r.engine.lastOut(0);
        int flags = 0, steps = 0, mismatched = 0;
        for (int i = 0; i < 9600; ++i) {
            r.step(kC5);
            const bool moved = r.engine.lastOut(0) != prev;
            prev = r.engine.lastOut(0);
            flags += r.out.noteChanged[0] ? 1 : 0;
            steps += moved ? 1 : 0;
            mismatched += r.out.noteChanged[0] != moved ? 1 : 0;
        }
        const std::string name = every ? "with Every note, " : "with Every note off, ";
        check(steps == (every ? 12 : 7) && flags == steps, name + "a glide from C4 to C5 flags each of its " +
              std::to_string(steps) + " notes: " + std::to_string(flags) + " flags");
        check(mismatched == 0, name + "each flag falls on the sample the output steps");
    }
}

// A strum start delay holds a channel's note change until the delay ends, in Quantize → Slew: with a 100 ms Up strum on
// two channels, channel 1 flags at once, and channel 2 on the sample its output starts gliding, 100 ms on, once.
void testStrumDelaysTheFlag() {
    Rig r(2);
    r.s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    r.glide(0.1f);
    r.s.strum.enabled = true; r.s.strum.direction = 0; r.s.strum.spreadMs = 100.f;
    r.flagsOver(4800, kC4);
    const float held = r.engine.lastOut(1);
    int firstFlag[2] = {-1, -1}, flags[2] = {0, 0}, moved = -1;
    for (int i = 0; i < 9600; ++i) {
        r.step(kE4);
        for (int c = 0; c < 2; ++c) if (r.out.noteChanged[c]) { ++flags[c]; if (firstFlag[c] < 0) firstFlag[c] = i; }
        if (moved < 0 && r.engine.lastOut(1) != held) moved = i;
    }
    check(flags[0] == 1 && firstFlag[0] == 0, "Strum: the first channel flags its note change at once");
    check(flags[1] == 1 && firstFlag[1] >= 4799 && firstFlag[1] <= 4803,
          "Strum: the second channel flags once, when its 100 ms start delay ends: sample " + std::to_string(firstFlag[1]));
    check(firstFlag[1] == moved, "Strum: the second channel's flag falls on the sample its output starts gliding");
}

// A channel at 0% plays no note, so its input moving flags nothing; raised again, it flags only when the note it plays
// differs from the one it played before it went to 0%.
void testZeroStrength() {
    Rig r;
    r.flagsOver(100, kE4);
    r.strength(0, 0.f);
    check(r.flagsOver(100, kE4) == 0, "turning a channel to 0% flags no note change");
    check(r.flagsOver(100, kG4) + r.flagsOver(100, kC4) == 0, "a channel at 0% flags no note change as its input moves");
    r.strength(0, 1.f);
    check(r.flagsOver(1, kG4) == 1, "raised again on G4, after E4 before 0%, the channel flags a note change");
    check(r.flagsOver(100, kG4) == 0, "then holding G4 flags none");
    r.strength(0, 0.f);
    r.flagsOver(100, kE4);
    r.strength(0, 1.f);
    check(r.flagsOver(100, kG4) == 0, "raised again on G4, the note it played before 0%, the channel flags none");
}

// A channel joining the count flags one note change, on the sample it starts playing, which with no fade is the
// sample the count changes, and with a fade the sample POLY OUT's fade-out ends; the channels already playing flag
// none.
void testJoinFlagsOnce() {
    for (float fade : {0.f, 0.01f}) {
        Rig r(1);
        r.s.output.fadeSec = fade;
        r.flagsOver(4800, kE4);
        r.in.autoWidth = 2;
        int flags[2] = {0, 0}, firstFlag = -1, firstPlaying = -1;
        for (int i = 0; i < 4800; ++i) {
            r.step(kE4);
            for (int c = 0; c < 2; ++c) flags[c] += r.out.noteChanged[c] ? 1 : 0;
            if (firstFlag < 0 && r.out.noteChanged[1]) firstFlag = i;
            if (firstPlaying < 0 && r.out.playing >= 2) firstPlaying = i;
        }
        const std::string name = fade > 0.f ? "with a 10 ms fade, " : "with no fade, ";
        check(flags[1] == 1 && firstFlag == firstPlaying && firstFlag >= 0,
              name + "a channel joining flags once, on the sample it starts playing: sample " + std::to_string(firstFlag) +
              ", playing from " + std::to_string(firstPlaying));
        check(fade > 0.f ? firstPlaying > 400 : firstPlaying == 0, name + "the joining channel starts when the count switches");
        check(flags[0] == 0, name + "the channel already playing flags none");
    }
}

// Initialize starts every channel over from the note it plays, so the next note flags none, and the one after does;
// and a channel past the width flags none, however its input moves, its flag from its last pass cleared.
void testInitializeAndPastTheWidth() {
    Rig r(2);
    r.flagsOver(100, kC4);
    r.engine.initialize();
    int flags = 0;
    for (int i = 0; i < 100; ++i) {
        r.step(kE4);
        flags += (r.out.noteChanged[0] ? 1 : 0) + (r.out.noteChanged[1] ? 1 : 0);
    }
    check(flags == 0, "after Initialize, the next note flags no note change on either channel");
    check(r.flagsOver(1, kG4) == 1, "after Initialize, the note after it flags one");

    Rig w(8);
    w.s.output.fadeSec = 0.f;
    w.flagsOver(100, kC4);
    w.step(kE4);                                       // every channel flags, then 6 of them leave
    w.in.autoWidth = 2;
    int past = 0;
    for (float v : {kG4, kC5, kE4}) {
        for (int i = 0; i < 100; ++i) {
            w.step(v);
            for (int c = 2; c < 8; ++c) past += w.out.noteChanged[c] ? 1 : 0;
        }
    }
    check(past == 0, "channels past the width flag no note change as their inputs move");
}

} // namespace

namespace pqtests {
// Returns 0 when every change gate test passes.
int run_change_gate_tests() {
    failures = 0;
    testGateLength();
    testRetrigger();
    testReset();
    testLengthChangedWhileHigh();
    testStepAndHold();
    testGlideFlagsEachNote();
    testStrumDelaysTheFlag();
    testZeroStrength();
    testJoinFlagsOnce();
    testInitializeAndPastTheWidth();
    if (failures) std::fprintf(stderr, "Change gate tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
