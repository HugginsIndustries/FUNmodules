// Writes the output goldens to stdout from the real PolyQuanta module: POLY OUT, its channel count and every
// channel's voltage, and in a scenario that patches them, OUT 1-8, through process() in scenarios that exercise what
// the latch trajectory and slew goldens leave out: the poly-width ramp, the channel count and inputs, each channel's own
// IN and OUT and channel spreading, the output limit, each channel's STEP knob in steps, in an unequal tuning and across
// a tuning change too, its OCTAVE and DETUNE knobs, the quantize strength, 0% included, each direction's time, curve,
// Constant time and Every note, the vibrato's Rate turned up from 0 and back, strum's directions, the hold of a
// detuned note and the vibrato under a start-delay strum, Initialize, the lights and each channel's last output.
// `make -C tests/harness golden` writes build/harness/output_goldens.txt; the
// committed copy is tests/golden/output_goldens.txt.
//
// Each scenario runs on a fresh module in 12-EDO C major, Nearest, stickiness 5 cents, every channel quantized, with
// Constant time off, configured before its first process() call, unless its setup says otherwise. Rack's random generator is seeded
// before the first call, so Random strum draws the same delays on every run.
#include "harness_common.hpp"
#include "../TuningLookups.hpp"
#include <cstring>
#include <functional>

namespace {

const float C3 = -1.f, A3 = -0.25f, C4 = 0.f, D4 = 2.f / 12.f, E4 = 4.f / 12.f, F4 = 5.f / 12.f, G4 = 7.f / 12.f,
            A4 = 9.f / 12.f, C5 = 1.f, D5 = 1.f + 2.f / 12.f;
const float C5Plus30c = 1.f + 30.f / 1200.f;  // off the scale
const float kKnob1ms = 0.2f;  // a TIME knob at 0.2 is 1 ms an octave
const float kKnob3ms = 0.3f;  // and at 0.3 3.16 ms an octave
const int Post = (int)hi::dsp::QuantizerSettings::Post, Pre = (int)hi::dsp::QuantizerSettings::Pre;
typedef hi::dsp::ChannelKnob K;

struct Scenario {
    std::string name;
    std::string behavior;
    int pos;                                          // 0 = Pre, 1 = Post
    int inChannels;                                   // the input's channels at the start, 0 for no cable
    int samples;
    std::function<void(PolyQuanta&)> setup;           // after the scale, before the first process()
    std::function<void(PolyQuanta&, int)> atSample;   // inputs and setting changes for sample i
};

std::string chained(const char* name, int pos) { return std::string(name) + (pos == Post ? "/Post" : "/Pre"); }

// Holds each note in turn for n samples.
float noteAt(std::initializer_list<float> notes, int n, int i) {
    int k = i / n;
    for (float v : notes) { if (k-- == 0) return v; }
    return *(notes.end() - 1);
}

// From `from` to `to` over `n` samples, then held.
float rampAt(float from, float to, int n, int i) { return from + (to - from) * (float)std::min(i, n) / (float)n; }

void playChord(PolyQuanta& m, std::initializer_list<float> notes) {
    int c = 0;
    for (float v : notes) m.inputs[PolyQuanta::POLY_INPUT].setVoltage(v, c++);
}

void playAll(PolyQuanta& m, int channels, float v) {
    for (int c = 0; c < channels; ++c) m.inputs[PolyQuanta::POLY_INPUT].setVoltage(v, c);
}

// Knob k of channel c's block set to v.
void setKnob(PolyQuanta& m, int c, int k, float v) { m.params[(size_t)PolyQuanta::blockParam(c, k)].setValue(v); }

// Every channel's rise and fall TIME knobs at `knob`.
void slewAll(PolyQuanta& m, float knob) {
    for (int c = 0; c < PolyQuanta::kChannels; ++c) { setKnob(m, c, K::RiseTime, knob); setKnob(m, c, K::FallTime, knob); }
}

// Every channel at 0% quantize strength, playing its input (Raw voices at 0%).
void rawVoices(PolyQuanta& m) {
    for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Strength, 0.f);
}

// Channel c's slew options for the rise and the fall.
void slewOptions(PolyQuanta& m, int c, bool everyRise, bool everyFall, bool constantRise, bool constantFall) {
    hi::dsp::ChannelSettings& ch = m.settings.channels[c];
    ch.everyNote[hi::dsp::kRise] = everyRise; ch.everyNote[hi::dsp::kFall] = everyFall;
    ch.constantTime[hi::dsp::kRise] = constantRise; ch.constantTime[hi::dsp::kFall] = constantFall;
}

// Channel c's own IN patched with a cable of `voices` voices, 0 to pull it, as Rack's engine marks a port.
void plugIn(PolyQuanta& m, int c, int voices = 1) { m.inputs[PolyQuanta::CH_INPUT + c].channels = voices; }
void playIn(PolyQuanta& m, int c, float v, int voice = 0) { m.inputs[PolyQuanta::CH_INPUT + c].setVoltage(v, voice); }

// OUT 1 to OUT n patched, which the scenario records after POLY OUT.
void patchOuts(PolyQuanta& m, int n) {
    for (int c = 0; c < n; ++c) m.outputs[PolyQuanta::CH_OUTPUT + c].channels = 1;
}

// Each channel's STEP knob c semitones up, so each channel plays a note of its own.
void semitoneOffsets(PolyQuanta& m) {
    for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Step, (float)c / 12.f);
}

void otonalEveryNote(PolyQuanta& m) {
    m.tuning.changeToUnequal(pqtests::builtIn("Otonal 8–16"));
    m.tuning.setScaleMask(allOn(8));
}

// Bohlen-Pierce with every note, 13 steps to the tritave.
void bohlenPierce(PolyQuanta& m) {
    const hi::music::NonOctavePreset& p = pqtests::nonOctavePreset("Bohlen-Pierce");
    setTuning(m, [&p](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningNonOctave; t.nonOctaveSteps = p.steps; t.nonOctavePeriodOct = p.periodOct;
        t.rootNote = 0; t.mask = allOn(p.steps);
    });
}

void strum(PolyQuanta& m, int direction) {
    hi::dsp::StrumSettings& s = m.settings.strum;
    s.enabled = true; s.direction = direction; s.spreadMs = 2.f;  // 2 ms apart
}

// Rack's Initialize, the module's onReset(ResetEvent): every setting and every param to a new module's.
void initialize(PolyQuanta& m) {
    rack::engine::Module::ResetEvent e;
    static_cast<rack::engine::Module&>(m).onReset(e);
}

void outputStage(std::vector<Scenario>& s) {
    s.push_back({"polyFade/Post", "forced to 2 channels, then 4 with a 5 ms fade, on a 2-channel input: every channel fades out and in, and the 2 past the input read 0 V plus their offsets",
                 Post, 2, 600,
                 [](PolyQuanta& m) {
                     m.settings.output.forcedChannels = 2; m.settings.output.fadeSec = 0.005f;
                     setKnob(m, 2, K::Step, 4.f / 12.f); setKnob(m, 3, K::Step, 7.f / 12.f);
                 },
                 [](PolyQuanta& m, int i) {
                     if (i == 100) m.settings.output.forcedChannels = 4;
                     playChord(m, {E4, G4});
                 }});
    s.push_back({"widthDown/Post", "4 to 2 channels with no fade: channels 3 and 4 leave the output and their lights go dark", Post, 4, 400,
                 [](PolyQuanta& m) { m.settings.output.fadeSec = 0.f; },
                 [](PolyQuanta& m, int i) {
                     if (i == 200) m.inputs[PolyQuanta::POLY_INPUT].channels = 2;
                     playChord(m, {C4, E4, G4, C5});
                 }});
    for (int pos : {Post, Pre})
        s.push_back({chained("widthReadded", pos),
                     "20 cents of stickiness, the most, 3 to 2 channels with no fade while channel 3 plays D4, then back to 3 with its input at 0.26 V, inside D4's stickiness: it starts again on its nearest note, E4",
                     pos, 3, 500,
                     [](PolyQuanta& m) { m.settings.output.fadeSec = 0.f; m.settings.quantizer.stickinessCents = 20.f; },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                         if (i == 150) in.channels = 2;
                         if (i == 300) in.channels = 3;
                         playChord(m, {C4, G4, i < 200 ? D4 : 0.26f});
                     }});
    s.push_back({"monoInput/Post", "a mono input to 3 forced channels: each channel plays it plus its own offset", Post, 1, 300,
                 [](PolyQuanta& m) {
                     m.settings.output.forcedChannels = 3;
                     setKnob(m, 1, K::Step, 4.f / 12.f); setKnob(m, 2, K::Step, 7.f / 12.f);
                 },
                 [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::POLY_INPUT].setVoltage(i < 150 ? C4 : F4, 0); }});
    s.push_back({"unplugged/Post", "no input cable: 8 channels, each playing its own offset's note", Post, 0, 50,
                 [](PolyQuanta& m) {
                     for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Step, 0.1f * (float)c - 0.75f);
                 },
                 [](PolyQuanta&, int) {}});
    s.push_back({"outClip/Post", "strength 0%, OCTAVE +1, a ramp from 8.5 V to 9.5 V: the output clamps at 10 V", Post, 1, 250,
                 [](PolyQuanta& m) { rawVoices(m); setKnob(m, 0, K::Octave, 1.f); },
                 [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::POLY_INPUT].setVoltage(rampAt(8.5f, 9.5f, 200, i), 0); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("pastTen", pos),
                     "both channels on a ramp from 9 V to 11 V, channel 1 with its OCTAVE at -1: channel 1 plays the notes from 9 V to 11 V an octave down, up to 10 V, as nothing limits it before the output, and channel 2 stops at the output's 10 V (Output limit)",
                     pos, 2, 620,
                     [](PolyQuanta& m) { setKnob(m, 0, K::Octave, -1.f); },
                     [](PolyQuanta& m, int i) { playAll(m, 2, rampAt(9.f, 11.f, 600, i)); }});
}

void channels(std::vector<Scenario>& s) {
    s.push_back({"channelOffsets/Post",
                 "Bohlen-Pierce, strength 0%: STEP knobs at 3, 2 and -5 steps of 13, then -5, 11 and 0: each plays its whole steps",
                 Post, 3, 300,
                 [](PolyQuanta& m) {
                     bohlenPierce(m); rawVoices(m);
                     const float steps[] = {3.f, 2.f, -5.f};
                     for (int c = 0; c < 3; ++c) setKnob(m, c, K::Step, steps[c] / 13.f);
                 },
                 [](PolyQuanta& m, int i) {
                     const float steps[] = {-5.f, 11.f, 0.f};
                     if (i == 150) for (int c = 0; c < 3; ++c) setKnob(m, c, K::Step, steps[c] / 13.f);
                     playAll(m, 3, 0.f);
                 }});
    s.push_back({"stepPeriods/Post",
                 "strength 0%, STEP knobs at +1 and -1 period and 0.3 of one, in 12-EDO, then Bohlen-Pierce from sample 100: each knob stays where it is and plays its share of the new period, +12, -12 and +4 steps of 12-EDO, then +13, -13 and +4 of 13",
                 Post, 3, 200,
                 [](PolyQuanta& m) {
                     rawVoices(m);
                     const float periods[] = {1.f, -1.f, 0.3f};
                     for (int c = 0; c < 3; ++c) setKnob(m, c, K::Step, periods[c]);
                 },
                 [](PolyQuanta& m, int i) {
                     if (i == 100) bohlenPierce(m);
                     playAll(m, 3, 0.f);
                 }});
    s.push_back({"unequalOffsets/Post",
                 "Otonal 8–16 with every note, on a ramp from -0.5 V to 1.5 V: channel offsets of +4, -3 and +1 steps: each channel plays the note its steps count to from the input's place among the notes",
                 Post, 3, 620,
                 [](PolyQuanta& m) {
                     otonalEveryNote(m);
                     const float steps[] = {4.f, -3.f, 1.f};
                     for (int c = 0; c < 3; ++c) setKnob(m, c, K::Step, steps[c] / 8.f);
                 },
                 [](PolyQuanta& m, int i) { playAll(m, 3, rampAt(-0.5f, 1.5f, 600, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("periodShift", pos), "Bohlen-Pierce, OCTAVE knobs at -2, 0 and +1 on a ramp from -0.5 V to 0.5 V: each channel plays its note whole tritaves away",
                     pos, 3, 620,
                     [](PolyQuanta& m) {
                         bohlenPierce(m);
                         setKnob(m, 0, K::Octave, -2.f); setKnob(m, 2, K::Octave, 1.f);
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 3, rampAt(-0.5f, 0.5f, 600, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("chainArithmetic", pos),
                     "Bohlen-Pierce, on a ramp from -3 V to 3 V: channel 1 at 0% strength with STEP at 1 step and OCTAVE +1, channel 2 at 30% strength with OCTAVE -2",
                     pos, 2, 220,
                     [](PolyQuanta& m) {
                         bohlenPierce(m);
                         setKnob(m, 0, K::Strength, 0.f); setKnob(m, 0, K::Octave, 1.f); setKnob(m, 0, K::Step, 1.f / 13.f);
                         setKnob(m, 1, K::Strength, 0.3f); setKnob(m, 1, K::Octave, -2.f);
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 2, rampAt(-3.f, 3.f, 200, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("strength", pos), "30% strength with a 1 ms/oct slew, through notes on and off the scale: the output is 30% of the way from the input to its note",
                     pos, 1, 600,
                     [](PolyQuanta& m) { setKnob(m, 0, K::Strength, 0.3f); slewAll(m, kKnob1ms); },
                     [](PolyQuanta& m, int i) {
                         m.inputs[PolyQuanta::POLY_INPUT].setVoltage(noteAt({C4, C5Plus30c, E4 + 0.04f, A3, G4 - 0.03f}, 120, i), 0);
                     }});
    for (int pos : {Post, Pre})
        s.push_back({chained("strengthZeroAndBack", pos),
                     "20 cents of stickiness, the most, D4 held, then strength 0% at sample 150 with the input at 0.26 V, inside D4's stickiness, and 100% at 400 before a ramp: it plays the input, then starts again on its nearest note, E4",
                     pos, 1, 600, [](PolyQuanta& m) { m.settings.quantizer.stickinessCents = 20.f; },
                     [](PolyQuanta& m, int i) {
                         if (i == 150) setKnob(m, 0, K::Strength, 0.f);
                         if (i == 400) setKnob(m, 0, K::Strength, 1.f);
                         m.inputs[PolyQuanta::POLY_INPUT].setVoltage(i < 150 ? D4 : rampAt(0.26f, 0.5f, 200, std::max(i - 400, 0)), 0);
                     }});
    for (int pos : {Post, Pre})
        s.push_back({chained("shapes", pos), "rise curve 0.6 and fall curve -0.6 with 3.16 ms/oct rise and fall times, an octave up and back: the rise starts slow and speeds up, the fall starts fast and slows, and each takes the slew's time",
                     pos, 1, 800,
                     [](PolyQuanta& m) {
                         slewAll(m, kKnob3ms);
                         setKnob(m, 0, K::RiseCurve, 0.6f); setKnob(m, 0, K::FallCurve, -0.6f);
                     },
                     [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::POLY_INPUT].setVoltage(noteAt({C4, C5, C4}, 300, i) , 0); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("riseAndFall", pos),
                     "an octave up and back on 3 channels: channel 1 rises at 3.16 ms/oct and falls at once, channel 2 rises at once and falls at 3.16 ms/oct with a fall curve of -0.6, and channel 3 rises at 1 ms/oct with a rise curve of 0.6 and falls at 3.16 ms/oct: each channel's knobs shape only its own glides",
                     pos, 3, 800,
                     [](PolyQuanta& m) {
                         setKnob(m, 0, K::RiseTime, kKnob3ms);
                         setKnob(m, 1, K::FallTime, kKnob3ms); setKnob(m, 1, K::FallCurve, -0.6f);
                         setKnob(m, 2, K::RiseTime, kKnob1ms); setKnob(m, 2, K::RiseCurve, 0.6f); setKnob(m, 2, K::FallTime, kKnob3ms);
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 3, noteAt({C4, C5, C4}, 300, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("constantPerDirection", pos),
                     "3.16 ms/oct rise and fall on 3 channels, an octave up, back down, then up to G4 and turned down to C4 halfway: channel 1's rise has Constant time and its fall follows, channel 2 the other way round, and channel 3 both: each constant move takes the time whatever its distance, and a glide that turns between a constant direction and a following one carries on from where it is",
                     pos, 3, 1000,
                     [](PolyQuanta& m) {
                         slewAll(m, kKnob3ms);
                         slewOptions(m, 0, false, false, true, false);
                         slewOptions(m, 1, false, false, false, true);
                         slewOptions(m, 2, false, false, true, true);
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 3, i < 600 ? noteAt({C4, C5, C4}, 200, i) : i < 680 ? G4 : C4); }});
    s.push_back({"everyNotePerDirection/Post",
                 "3.16 ms/oct rise and fall on 3 channels, an octave up, back down, then up to C5 and turned down to C4 when about halfway: channel 1 has Every note on its rise, channel 2 on its fall and channel 3 on both: each glide plays every note only in a direction with it on, and a glide that turns into one picks up from the note playing",
                 Post, 3, 1000,
                 [](PolyQuanta& m) {
                     slewAll(m, kKnob3ms);
                     slewOptions(m, 0, true, false, false, false);
                     slewOptions(m, 1, false, true, false, false);
                     slewOptions(m, 2, true, true, false, false);
                 },
                 [](PolyQuanta& m, int i) { playAll(m, 3, i < 600 ? noteAt({C4, C5, C4}, 200, i) : i < 680 ? C5 : C4); }});
}

void jacks(std::vector<Scenario>& s) {
    s.push_back({"jacks/Post",
                 "IN 1 at D4 and IN 3 at A4 over POLY IN's C4, E4, G4 and C5, with OUT 1-4 patched: channels 1 and 3 play their own INs and 2 and 4 POLY IN's voices, each on POLY OUT and its own OUT; at sample 150 IN 3 is pulled and channel 3 plays POLY IN's G4",
                 Post, 4, 300,
                 [](PolyQuanta& m) { plugIn(m, 0); plugIn(m, 2); patchOuts(m, 4); },
                 [](PolyQuanta& m, int i) {
                     if (i == 150) plugIn(m, 2, 0);
                     playChord(m, {C4, E4, G4, C5});
                     playIn(m, 0, D4); playIn(m, 2, A4);
                 }});
    s.push_back({"spreading/Post",
                 "channel spreading on, no fade, each channel's offset c semitones up, IN 1 at E4 and IN 5 at G4 with POLY IN unplugged and OUT 1-8 patched: channels 1-4 play IN 1 and 5-8 IN 5, each plus its offset, 8 playing; at sample 200 spreading goes off: Auto plays 5, channels 2-4 play 0 V plus their offsets, and OUT 6-8 go to 0 V",
                 Post, 0, 400,
                 [](PolyQuanta& m) {
                     m.settings.output.spreading = true; m.settings.output.fadeSec = 0.f;
                     semitoneOffsets(m); plugIn(m, 0); plugIn(m, 4); patchOuts(m, 8);
                 },
                 [](PolyQuanta& m, int i) {
                     if (i == 200) m.settings.output.spreading = false;
                     playIn(m, 0, E4); playIn(m, 4, G4);
                 }});
    s.push_back({"polyInIn/Post",
                 "a 3-voice cable in IN 2 at E4, G4 and C5 over POLY IN's C4 and D4, with OUT 1-2 patched: channel 2 plays IN 2's first voice, E4; at sample 100 its first voice goes to F4 and its others move, and channel 2 plays F4",
                 Post, 2, 200,
                 [](PolyQuanta& m) { plugIn(m, 1, 3); patchOuts(m, 2); },
                 [](PolyQuanta& m, int i) {
                     playChord(m, {C4, D4});
                     playIn(m, 1, i < 100 ? E4 : F4, 0); playIn(m, 1, i < 100 ? G4 : A4, 1); playIn(m, 1, i < 100 ? C5 : D5, 2);
                 }});
    s.push_back({"fadeKeepsJacks/Post",
                 "channel 1 gliding from C4 to C5 at 20 ms an octave from sample 50 over a 2-voice POLY IN, with OUT 1-3 patched and a 5 ms fade, then IN 3 plugged at G4 at sample 100: Auto plays 3, POLY OUT fades out, switches and fades in, while OUT 1 carries channel 1's glide unfaded and unrestarted, and OUT 3 starts at G4 at the switch",
                 Post, 2, 1100,
                 [](PolyQuanta& m) {
                     m.settings.output.fadeSec = 0.005f; patchOuts(m, 3);
                     setKnob(m, 0, K::RiseTime, 0.46f); setKnob(m, 0, K::FallTime, 0.46f);  // 20 ms an octave
                 },
                 [](PolyQuanta& m, int i) {
                     if (i == 100) plugIn(m, 2);
                     playChord(m, {i < 50 ? C4 : C5, E4});
                     playIn(m, 2, G4);
                 }});
}

void strums(std::vector<Scenario>& s) {
    s.push_back({"strumDown/Post", "start-delay strum, Down, 2 ms apart, 3 channels with 1 ms/oct slews: the last channel moves first, each holding its note through its delay",
                 Post, 3, 500,
                 [](PolyQuanta& m) { strum(m, 1); slewAll(m, kKnob1ms); },
                 [](PolyQuanta& m, int i) { if (i < 100) playChord(m, {C4, E4, G4}); else playChord(m, {D4, F4, A4}); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("detuneStrum", pos),
                     "start-delay strum, Up, 2 ms apart, 3 channels with 1 ms/oct slews and detunes of +25, -40 and +100 cents, from C major to D minor: each channel plays its note detuned, and holds it, detuned once, through its delay",
                     pos, 3, 500,
                     [](PolyQuanta& m) {
                         strum(m, 0); slewAll(m, kKnob1ms);
                         const float cents[] = {25.f, -40.f, 100.f};
                         for (int c = 0; c < 3; ++c) setKnob(m, c, K::Detune, cents[c]);
                     },
                     [](PolyQuanta& m, int i) { if (i < 100) playChord(m, {C4, E4, G4}); else playChord(m, {D4, F4, A4}); }});
    s.push_back({"strumRandom/Post", "start-delay strum, Random, 2 ms apart, 4 channels with 1 ms/oct slews, from a seeded generator: each channel waits its drawn delay",
                 Post, 4, 700,
                 [](PolyQuanta& m) { strum(m, 2); slewAll(m, kKnob1ms); },
                 [](PolyQuanta& m, int i) {
                     if (i < 100) playChord(m, {C4, E4, G4, C5});
                     else if (i < 400) playChord(m, {D4, F4, A4, D5});
                     else playChord(m, {C3, E4, G4, C5});
                 }});
    for (int pos : {Post, Pre})
        s.push_back({chained("initialize", pos),
                     "start-delay strum, Up, with 1 ms/oct slews, 20 cents of stickiness and channel 2's STEP at +2 steps, then Initialize mid-strum with channel 1 at 0.26 V, inside D4's stickiness: every knob and setting returns to a new module's, with the strum off and 12-EDO's every note in the scale, so channel 1's latch starts again on D#4, its nearest note, and the channels carry on from there",
                     pos, 3, 500,
                     [](PolyQuanta& m) {
                         strum(m, 0); slewAll(m, kKnob1ms); m.settings.quantizer.stickinessCents = 20.f;
                         setKnob(m, 1, K::Step, 2.f / 12.f);
                     },
                     [](PolyQuanta& m, int i) {
                         if (i == 150) initialize(m);
                         if (i < 100) playChord(m, {C4, E4, G4}); else playChord(m, {i < 140 ? D4 : 0.26f, F4, A4});
                     }});
    for (int pos : {Post, Pre})
        s.push_back({chained("vibratoStrum", pos),
                     "the vibrato on at 20 Hz, 100 cents each way after 1 ms, under a start-delay strum, Up, 2 ms apart, 3 channels with 1 ms/oct slews: each note plays for the vibrato's delay, then wobbles; at the chord change each channel holds its old note through its strum delay, its vibrato running on, then its new note starts the vibrato's delay again",
                     pos, 3, 500,
                     [](PolyQuanta& m) {
                         strum(m, 0); slewAll(m, kKnob1ms);
                         for (int c = 0; c < 3; ++c) {
                             setKnob(m, c, K::Rate, hi::dsp::rateHzTurn(20.f)); setKnob(m, c, K::Depth, hi::dsp::depthCentsTurn(100.f)); setKnob(m, c, K::Delay, 0.001f);
                         }
                     },
                     [](PolyQuanta& m, int i) { if (i < 200) playChord(m, {C4, E4, G4}); else playChord(m, {D4, F4, A4}); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("vibratoRate", pos),
                     "2 channels on E4, each with a 100-cent depth and a 1 ms delay: channel 1's Rate raised from 0 to 20 Hz at sample 100, dropped to 0 at 300 and raised again at 350, and channel 2's left at 0: at 0 a channel plays its note, and each raise from 0 starts the vibrato's delay and cycle again",
                     pos, 2, 600,
                     [](PolyQuanta& m) {
                         for (int c = 0; c < 2; ++c) { setKnob(m, c, K::Depth, hi::dsp::depthCentsTurn(100.f)); setKnob(m, c, K::Delay, 0.001f); }
                     },
                     [](PolyQuanta& m, int i) {
                         if (i == 100 || i == 350) setKnob(m, 0, K::Rate, hi::dsp::rateHzTurn(20.f));
                         if (i == 300) setKnob(m, 0, K::Rate, 0.f);
                         playAll(m, 2, E4);
                     }});
}

std::vector<Scenario> scenarios() {
    std::vector<Scenario> s;
    outputStage(s);
    channels(s);
    jacks(s);
    strums(s);
    return s;
}

void runScenario(const Scenario& sc) {
    PolyQuanta* m = new PolyQuanta();
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    // Mark the ports patched the way the engine does (see harness_common.hpp).
    m->inputs[PolyQuanta::POLY_INPUT].channels = sc.inChannels;
    m->outputs[PolyQuanta::POLY_OUTPUT].channels = 1;
    setTuning(*m, [](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningEdo; t.edo = 12; t.rootNote = 0; t.mask = maskFrom(12, {0, 2, 4, 5, 7, 9, 11});
    });
    hi::dsp::QuantizerSettings& q = m->settings.quantizer;
    q.position = sc.pos; q.roundMode = 1; q.stickinessCents = 5.f;
    // The follower, which the scenarios record; a scenario of the slew options turns Constant time on itself
    for (hi::dsp::ChannelSettings& c : m->settings.channels) c.constantTime[hi::dsp::kRise] = c.constantTime[hi::dsp::kFall] = false;
    sc.setup(*m);
    rack::random::local().seed(1, 2);
    std::printf("S %s %d %s\n", sc.name.c_str(), sc.samples, sc.behavior.c_str());
    rack::engine::Output& out = m->outputs[PolyQuanta::POLY_OUTPUT];
    // The OUT jacks the setup patched, recorded after POLY OUT
    int jacks = 0;
    while (jacks < PolyQuanta::kChannels && m->outputs[PolyQuanta::CH_OUTPUT + jacks].isConnected()) ++jacks;
    int lastChannels = 0;
    float last[PolyQuanta::kChannels] = {0};
    float lastJacks[PolyQuanta::kChannels] = {0};
    // Bitwise change test so the golden records every distinct output value.
    auto record = [](float v, float& kept) { const bool moved = std::memcmp(&v, &kept, sizeof v) != 0; kept = v; return moved; };
    for (int i = 0; i < sc.samples; ++i) {
        sc.atSample(*m, i);
        m->process(args); args.frame++;
        const int channels = out.getChannels();
        bool changed = i == 0 || channels != lastChannels;
        for (int c = 0; c < channels; ++c) changed = record(out.getVoltage(c), last[c]) || changed;
        for (int c = 0; c < jacks; ++c) changed = record(m->outputs[PolyQuanta::CH_OUTPUT + c].getVoltage(), lastJacks[c]) || changed;
        lastChannels = channels;
        if (changed) {
            std::printf("%d %d", i, channels);
            for (int c = 0; c < channels; ++c) std::printf(" %.9g", last[c]);
            if (jacks > 0) std::printf(" |");
            for (int c = 0; c < jacks; ++c) std::printf(" %.9g", lastJacks[c]);
            std::printf("\n");
        }
    }
    std::printf("L");
    for (int l = 0; l < PolyQuanta::LIGHTS_LEN; ++l) std::printf(" %.9g", m->lights[l].getBrightness());
    std::printf("\nV");
    for (int c = 0; c < PolyQuanta::kChannels; ++c) std::printf(" %.9g", m->engine.lastOut(c));
    std::printf("\nE\n");
    delete m;
}

} // namespace

int main() {
    initRackContext();
    std::printf("# PolyQuanta output goldens.\n");
    std::printf("# Written by tests/harness/output_golden.cpp from PolyQuanta::process() (plugin float flags).\n");
    std::printf("# Scenarios: 12-EDO C major, Nearest, stickiness 5 cents, every channel quantized, unless a scenario's\n");
    std::printf("# setup in output_golden.cpp says otherwise; Rack's random generator seeded before the first call.\n");
    std::printf("# Block: \"S <name> <samples> <behavior>\", then \"<sample> <channels> <V>...\" with the output's channel\n");
    std::printf("# count and each channel's voltage, after the poly-width ramp, then in a scenario that patches OUT 1 on,\n");
    std::printf("# \" |\" and each patched OUT jack's voltage, for sample 0 and every sample where any of them changes.\n");
    std::printf("# After the last sample: \"L\" with each light's brightness, green and red\n");
    std::printf("# for channel 1 first; \"V\" with each channel's last output, before the ramp; then \"E\".\n");
    for (const Scenario& sc : scenarios()) runScenario(sc);
    return 0;
}
