// Writes the output goldens to stdout from the real PolyQuanta module: the output port, its channel count and every
// channel's voltage, through process() in scenarios that exercise what the latch trajectory and slew goldens leave
// out: the poly-width ramp, the channel count and inputs, the output clip, the Range stage and its
// offset, the Global knobs' modes and banks, each channel's offset in steps, in an unequal tuning too, its period
// shift, scale and detune, the quantize strength, 0% included, the glide shapes, strum's directions, the hold of a
// detuned note and the vibrato under a start-delay strum, Initialize, the lights, and the settings
// process() copies from the knobs. `make -C tests/harness golden` writes build/harness/output_goldens.txt; the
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
const float kKnob1ms = 0.2f;  // a slew-time knob at 0.2 is 1 ms an octave
const float kKnob3ms = 0.3f;  // and at 0.3 3.16 ms an octave
const int Post = (int)hi::dsp::QuantizerSettings::Post, Pre = (int)hi::dsp::QuantizerSettings::Pre;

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
    for (float v : notes) m.inputs[PolyQuanta::IN_INPUT].setVoltage(v, c++);
}

void playAll(PolyQuanta& m, int channels, float v) {
    for (int c = 0; c < channels; ++c) m.inputs[PolyQuanta::IN_INPUT].setVoltage(v, c);
}

void slewAll(PolyQuanta& m, float knob) {
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) m.params[PolyQuanta::SL_PARAM[c]].setValue(knob);
}

// Every channel at 0% quantize strength, playing its input (Raw voices at 0%).
void rawVoices(PolyQuanta& m) {
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) m.settings.channels[c].quantizeStrength = 0.f;
}

// The Global offset knob in Range offset mode (`range`) or Global offset mode at `volts`. The mode is set in the
// settings too, as a patch loads it, since process() moves the knob to the other mode's bank when the switch changes.
void globalOffsetKnob(PolyQuanta& m, bool range, float volts) {
    m.settings.globals.offset.mode = range;
    m.params[PolyQuanta::GLOBAL_OFFSET_MODE_PARAM].setValue(range ? 1.f : 0.f);
    m.params[PolyQuanta::GLOBAL_OFFSET_PARAM].setValue(volts);
}

void otonalEveryNote(PolyQuanta& m) {
    m.tuning.changeToUnequal(pqtests::builtIn("Otonal 8–16"));
    m.tuning.setScaleMask(allOn(8));
}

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

// Rack's Initialize: its params to their defaults, then the module's own onReset().
void initialize(PolyQuanta& m) {
    rack::engine::Module::ResetEvent e;
    static_cast<rack::engine::Module&>(m).onReset(e);
}

void outputStage(std::vector<Scenario>& s) {
    s.push_back({"polyFade/Post", "forced to 2 channels, then 4 with a 5 ms fade, on a 2-channel input: every channel fades out and in, and the 2 past the input read 0 V plus their offsets",
                 Post, 2, 600,
                 [](PolyQuanta& m) {
                     m.settings.output.forcedChannels = 2; m.settings.output.fadeSec = 0.005f;
                     m.params[PolyQuanta::OFF_PARAM[2]].setValue(E4); m.params[PolyQuanta::OFF_PARAM[3]].setValue(G4);
                 },
                 [](PolyQuanta& m, int i) {
                     if (i == 100) m.settings.output.forcedChannels = 4;
                     playChord(m, {E4, G4});
                 }});
    s.push_back({"widthDown/Post", "4 to 2 channels with no fade: channels 3 and 4 leave the output and their lights go dark", Post, 4, 400,
                 [](PolyQuanta& m) { m.settings.output.fadeSec = 0.f; },
                 [](PolyQuanta& m, int i) {
                     if (i == 200) m.inputs[PolyQuanta::IN_INPUT].channels = 2;
                     playChord(m, {C4, E4, G4, C5});
                 }});
    for (int pos : {Post, Pre})
        s.push_back({chained("widthReadded", pos),
                     "20 cents of stickiness, the most, 3 to 2 channels with no fade while channel 3 plays D4, then back to 3 with its input at 0.26 V, inside D4's stickiness: it starts again on its nearest note, E4",
                     pos, 3, 500,
                     [](PolyQuanta& m) { m.settings.output.fadeSec = 0.f; m.settings.quantizer.stickinessCents = 20.f; },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::IN_INPUT];
                         if (i == 150) in.channels = 2;
                         if (i == 300) in.channels = 3;
                         playChord(m, {C4, G4, i < 200 ? D4 : 0.26f});
                     }});
    s.push_back({"monoInput/Post", "a mono input to 3 forced channels: each channel plays it plus its own offset", Post, 1, 300,
                 [](PolyQuanta& m) {
                     m.settings.output.forcedChannels = 3;
                     m.params[PolyQuanta::OFF_PARAM[1]].setValue(E4); m.params[PolyQuanta::OFF_PARAM[2]].setValue(G4);
                 },
                 [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::IN_INPUT].setVoltage(i < 150 ? C4 : F4, 0); }});
    s.push_back({"unplugged/Post", "no input cable: 16 channels, each playing its own offset's note", Post, 0, 50,
                 [](PolyQuanta& m) {
                     for (int c = 0; c < hi::dsp::kChannelCount; ++c) m.params[PolyQuanta::OFF_PARAM[c]].setValue(0.1f * (float)c - 0.75f);
                 },
                 [](PolyQuanta&, int) {}});
    s.push_back({"outClip/Post", "strength 0%, period shift +1, a ramp from 8.5 V to 9.5 V: the output clamps at 10 V", Post, 1, 250,
                 [](PolyQuanta& m) { rawVoices(m); m.settings.channels[0].periodShift = 1; },
                 [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::IN_INPUT].setVoltage(rampAt(8.5f, 9.5f, 200, i), 0); }});
    s.push_back({"outSoftClip/Post", "soft clip on a 10 Vpp window, strength 0%, a ramp from 3.5 V to 5.5 V on 2 channels, the second shifted +5 periods: the first rounds off at the window's 5 V, the second at the output's 10 V too",
                 Post, 2, 300,
                 [](PolyQuanta& m) {
                     rawVoices(m); m.settings.output.rangeVppIndex = 2; m.settings.output.softClip = true;
                     m.settings.channels[1].periodShift = 5;
                 },
                 [](PolyQuanta& m, int i) { playAll(m, 2, rampAt(3.5f, 5.5f, 250, i)); }});
}

void rangeStage(std::vector<Scenario>& s) {
    const auto ramp = [](float from, float to) {
        return [from, to](PolyQuanta& m, int i) { m.inputs[PolyQuanta::IN_INPUT].setVoltage(rampAt(from, to, 600, i), 0); };
    };
    for (int pos : {Post, Pre})
        s.push_back({chained("rangeClip", pos), "5 Vpp Clip on a ramp from -4 V to 4 V: the notes stop at the window's edges", pos, 1, 620,
                     [](PolyQuanta& m) { m.settings.output.rangeVppIndex = 3; }, ramp(-4.f, 4.f)});
    s.push_back({"rangeSoftClip/Post", "5 Vpp soft Clip on a ramp from -4 V to 4 V: the notes slow within 1 V of the window's edges", Post, 1, 620,
                 [](PolyQuanta& m) { m.settings.output.rangeVppIndex = 3; m.settings.output.softClip = true; }, ramp(-4.f, 4.f)});
    for (int pos : {Post, Pre})
        s.push_back({chained("rangeScale", pos), "5 Vpp Scale on a ramp from -12 V to 12 V: the notes span the window, and stop past ±10 V", pos, 1, 620,
                     [](PolyQuanta& m) { m.settings.output.rangeVppIndex = 3; m.settings.output.rangeMode = 1; }, ramp(-12.f, 12.f)});
    for (int pos : {Post, Pre})
        s.push_back({chained("rangeOffset", pos), "Range offset 1.5 V on a 5 Vpp Clip window, then 7 V, which plays 5 V, on a ramp from -4 V to 4 V each time: the window moves with it",
                     pos, 1, 1200,
                     [](PolyQuanta& m) { m.settings.output.rangeVppIndex = 3; globalOffsetKnob(m, true, 1.5f); },
                     [](PolyQuanta& m, int i) {
                         if (i == 600) m.params[PolyQuanta::GLOBAL_OFFSET_PARAM].setValue(7.f);
                         m.inputs[PolyQuanta::IN_INPUT].setVoltage(rampAt(-4.f, 4.f, 580, i % 600), 0);
                     }});
}

void globalKnobs(std::vector<Scenario>& s) {
    for (int pos : {Post, Pre})
        s.push_back({chained("globalSlew", pos),
                     "Global slew: Slew add 2 ms, then Attenuverter set to 2x, then Slew add's always-on off, then back to Slew add with Attenuverter's always-on, then that off: each mode brings back its value and applies while picked or always on",
                     pos, 2, 1400,
                     [](PolyQuanta& m) { slewAll(m, kKnob1ms); m.params[PolyQuanta::GLOBAL_SLEW_PARAM].setValue(hi::dsp::glide::secToKnob(0.002f)); },
                     [](PolyQuanta& m, int i) {
                         hi::dsp::GlobalKnobSettings& g = m.settings.globals;
                         if (i == 400) m.params[PolyQuanta::GLOBAL_SLEW_MODE_PARAM].setValue(1.f);
                         if (i == 500) m.params[PolyQuanta::GLOBAL_SLEW_PARAM].setValue(0.6f);
                         if (i == 800) g.slewAddAlwaysOn = false;
                         if (i == 1000) m.params[PolyQuanta::GLOBAL_SLEW_MODE_PARAM].setValue(0.f);
                         if (i == 1200) g.attenuverterAlwaysOn = false;
                         const bool up = (i / 200) % 2 == 1;
                         playChord(m, {up ? G4 : C4, up ? C5 : E4});
                     }});
    for (int pos : {Post, Pre})
        s.push_back({chained("globalOffset", pos),
                     "Global offset 0.3 V, 4 steps, on a 5 Vpp window, then Range offset set to 1.2 V, then Global offset's always-on off, then back to Global offset with Range offset's always-on, then that off: each mode brings back its value and applies while picked or always on",
                     pos, 2, 1100,
                     [](PolyQuanta& m) { m.settings.output.rangeVppIndex = 3; globalOffsetKnob(m, false, 0.3f); },
                     [](PolyQuanta& m, int i) {
                         hi::dsp::GlobalKnobSettings& g = m.settings.globals;
                         if (i == 200) m.params[PolyQuanta::GLOBAL_OFFSET_MODE_PARAM].setValue(1.f);
                         if (i == 300) m.params[PolyQuanta::GLOBAL_OFFSET_PARAM].setValue(1.2f);
                         if (i == 500) g.globalOffsetAlwaysOn = false;
                         if (i == 700) m.params[PolyQuanta::GLOBAL_OFFSET_MODE_PARAM].setValue(0.f);
                         if (i == 900) g.rangeOffsetAlwaysOn = false;
                         playChord(m, {E4, -3.5f});
                     }});
    s.push_back({"knobCopies/Post",
                 "Randomize's Amount, Time, Auto and Sync and the Global knobs move with Auto on and no clock: each is copied into its setting, Sync brings back each mode's time, Time isn't copied with Auto off, and nothing randomizes",
                 Post, 1, 1500,
                 [](PolyQuanta& m) { m.params[PolyQuanta::RND_AUTO_PARAM].setValue(1.f); },
                 [](PolyQuanta& m, int i) {
                     if (i == 100) m.params[PolyQuanta::RND_AMT_PARAM].setValue(0.4f);
                     if (i == 200) m.params[PolyQuanta::RND_TIME_PARAM].setValue(0.3f);
                     if (i == 400) m.params[PolyQuanta::RND_SYNC_PARAM].setValue(1.f);
                     if (i == 500) m.params[PolyQuanta::RND_TIME_PARAM].setValue(0.7f);
                     if (i == 700) m.params[PolyQuanta::RND_SYNC_PARAM].setValue(0.f);
                     if (i == 800) m.params[PolyQuanta::RND_AUTO_PARAM].setValue(0.f);
                     if (i == 900) m.params[PolyQuanta::RND_TIME_PARAM].setValue(0.9f);
                     if (i == 1000) m.params[PolyQuanta::GLOBAL_SLEW_PARAM].setValue(0.25f);
                     if (i == 1100) m.params[PolyQuanta::GLOBAL_OFFSET_MODE_PARAM].setValue(1.f);
                     if (i == 1200) m.params[PolyQuanta::GLOBAL_OFFSET_PARAM].setValue(2.f);
                     m.inputs[PolyQuanta::IN_INPUT].setVoltage(C4, 0);
                 }});
}

void channels(std::vector<Scenario>& s) {
    s.push_back({"channelOffsets/Post",
                 "Bohlen-Pierce, strength 0%: channel offsets of 0.373 V, 0.21 V and -0.6137 V, then -0.6137 V, 1.3 V and 0.05 V, plus -0.2 V of Global offset: each plays its whole steps added to the Global offset's",
                 Post, 3, 300,
                 [](PolyQuanta& m) {
                     bohlenPierce(m); rawVoices(m); globalOffsetKnob(m, false, -0.2f);
                     const float knobs[] = {0.373f, 0.21f, -0.6137f};
                     for (int c = 0; c < 3; ++c) m.params[PolyQuanta::OFF_PARAM[c]].setValue(knobs[c]);
                 },
                 [](PolyQuanta& m, int i) {
                     const float knobs[] = {-0.6137f, 1.3f, 0.05f};
                     if (i == 150) for (int c = 0; c < 3; ++c) m.params[PolyQuanta::OFF_PARAM[c]].setValue(knobs[c]);
                     playAll(m, 3, 0.f);
                 }});
    s.push_back({"unequalOffsets/Post",
                 "Otonal 8–16 with every note, on a ramp from -0.5 V to 1.5 V: channel offsets of +4, -3 and +1 steps, plus the Global offset's +1 step: each channel plays the note its steps count to from the input's place among the notes",
                 Post, 3, 620,
                 [](PolyQuanta& m) {
                     otonalEveryNote(m); globalOffsetKnob(m, false, 1.f / 8.f);
                     const float steps[] = {4.f, -3.f, 1.f};
                     for (int c = 0; c < 3; ++c) m.params[PolyQuanta::OFF_PARAM[c]].setValue(steps[c] / 8.f);
                 },
                 [](PolyQuanta& m, int i) { playAll(m, 3, rampAt(-0.5f, 1.5f, 600, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("periodShift", pos), "Bohlen-Pierce, period shifts of -2, 0 and +1 on a ramp from -0.5 V to 0.5 V: each channel plays its note whole tritaves away",
                     pos, 3, 620,
                     [](PolyQuanta& m) {
                         bohlenPierce(m);
                         m.settings.channels[0].periodShift = -2; m.settings.channels[2].periodShift = 1;
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 3, rampAt(-0.5f, 0.5f, 600, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("scaleBeforeOffset", pos), "each channel's scale before its offset, x2 with +6 steps, x-1, and x0.5 with -12 steps, on a ramp from -1 V to 1 V",
                     pos, 3, 620,
                     [](PolyQuanta& m) {
                         hi::dsp::ChannelSettings* ch = m.settings.channels;
                         ch[0].preScale = 2.f; ch[1].preScale = -1.f; ch[2].preScale = 0.5f;
                         m.params[PolyQuanta::OFF_PARAM[0]].setValue(0.5f); m.params[PolyQuanta::OFF_PARAM[2]].setValue(-1.f);
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 3, rampAt(-1.f, 1.f, 600, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("chainArithmetic", pos),
                     "Bohlen-Pierce, 10 Vpp Scale, Range offset 1.37 V, and Global offset 0.07 V, 1 step, and attenuverter 2.4x always on, on a ramp from -3 V to 3 V: channel 1 at 0% strength with offset 0.123 V, 1 step, x1.7 and shift +1, channel 2 at 30% strength with x-0.6 and shift -2",
                     pos, 2, 220,
                     [](PolyQuanta& m) {
                         bohlenPierce(m);
                         m.settings.output.rangeVppIndex = 2; m.settings.output.rangeMode = 1;
                         globalOffsetKnob(m, true, 1.37f);
                         m.settings.globals.offset.a = 0.07f;
                         m.settings.globals.slew.b = 0.62f;
                         m.settings.quantizer.strength = 0.3f;
                         hi::dsp::ChannelSettings* ch = m.settings.channels;
                         ch[0].quantizeStrength = 0.f; ch[0].periodShift = 1; ch[0].preScale = 1.7f;
                         ch[1].periodShift = -2; ch[1].preScale = -0.6f;
                         m.params[PolyQuanta::OFF_PARAM[0]].setValue(0.123f);
                     },
                     [](PolyQuanta& m, int i) { playAll(m, 2, rampAt(-3.f, 3.f, 200, i)); }});
    for (int pos : {Post, Pre})
        s.push_back({chained("strength", pos), "30% strength with a 1 ms/oct slew, through notes on and off the scale: the output is 30% of the way from the input to its note",
                     pos, 1, 600,
                     [](PolyQuanta& m) { m.settings.quantizer.strength = 0.3f; slewAll(m, kKnob1ms); },
                     [](PolyQuanta& m, int i) {
                         m.inputs[PolyQuanta::IN_INPUT].setVoltage(noteAt({C4, C5Plus30c, E4 + 0.04f, A3, G4 - 0.03f}, 120, i), 0);
                     }});
    for (int pos : {Post, Pre})
        s.push_back({chained("strengthZeroAndBack", pos),
                     "20 cents of stickiness, the most, D4 held, then strength 0% at sample 150 with the input at 0.26 V, inside D4's stickiness, and 100% at 400 before a ramp: it plays the input, then starts again on its nearest note, E4",
                     pos, 1, 600, [](PolyQuanta& m) { m.settings.quantizer.stickinessCents = 20.f; },
                     [](PolyQuanta& m, int i) {
                         if (i == 150) m.settings.channels[0].quantizeStrength = 0.f;
                         if (i == 400) m.settings.channels[0].quantizeStrength = 1.f;
                         m.inputs[PolyQuanta::IN_INPUT].setVoltage(i < 150 ? D4 : rampAt(0.26f, 0.5f, 200, std::max(i - 400, 0)), 0);
                     }});
    for (int pos : {Post, Pre})
        s.push_back({chained("shapes", pos), "rise shape 0.6 and fall shape -0.6 with a 3.16 ms/oct slew, an octave up and back: the rise starts slow and speeds up, the fall starts fast and slows, and each takes the slew's time",
                     pos, 1, 800,
                     [](PolyQuanta& m) {
                         slewAll(m, kKnob3ms);
                         m.params[PolyQuanta::RISE_SHAPE_PARAM].setValue(0.6f); m.params[PolyQuanta::FALL_SHAPE_PARAM].setValue(-0.6f);
                     },
                     [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::IN_INPUT].setVoltage(noteAt({C4, C5, C4}, 300, i) , 0); }});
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
                         for (int c = 0; c < 3; ++c) m.settings.channels[c].detuneCents = cents[c];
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
                     "start-delay strum, Up, with 1 ms/oct slews, 20 cents of stickiness and channel 2 at half scale, then Initialize mid-strum with channel 1 at 0.26 V, inside D4's stickiness: the knobs, delays and scales reset, channel 1's latch starts again on E4, and the channels carry on from there",
                     pos, 3, 500,
                     [](PolyQuanta& m) {
                         strum(m, 0); slewAll(m, kKnob1ms); m.settings.quantizer.stickinessCents = 20.f;
                         m.settings.channels[1].preScale = 0.5f;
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
                             hi::dsp::VibratoSettings& v = m.settings.channels[c].vibrato;
                             v.on = true; v.rateHz = 20.f; v.depthCents = 100.f; v.delaySec = 0.001f;
                         }
                     },
                     [](PolyQuanta& m, int i) { if (i < 200) playChord(m, {C4, E4, G4}); else playChord(m, {D4, F4, A4}); }});
}

std::vector<Scenario> scenarios() {
    std::vector<Scenario> s;
    outputStage(s);
    rangeStage(s);
    globalKnobs(s);
    channels(s);
    strums(s);
    return s;
}

void runScenario(const Scenario& sc) {
    PolyQuanta* m = new PolyQuanta();
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    // Mark the ports patched the way the engine does (see harness_common.hpp).
    m->inputs[PolyQuanta::IN_INPUT].channels = sc.inChannels;
    m->outputs[PolyQuanta::OUT_OUTPUT].channels = 1;
    setTuning(*m, [](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningEdo; t.edo = 12; t.rootNote = 0; t.mask = maskFrom(12, {0, 2, 4, 5, 7, 9, 11});
    });
    hi::dsp::QuantizerSettings& q = m->settings.quantizer;
    q.position = sc.pos; q.roundMode = 1; q.stickinessCents = 5.f;
    // The follower, which the scenarios record; a scenario of the slew options turns Constant time on itself
    for (hi::dsp::ChannelSettings& c : m->settings.channels) c.constantTime = false;
    sc.setup(*m);
    rack::random::local().seed(1, 2);
    std::printf("S %s %d %s\n", sc.name.c_str(), sc.samples, sc.behavior.c_str());
    rack::engine::Output& out = m->outputs[PolyQuanta::OUT_OUTPUT];
    int lastChannels = 0;
    float last[16] = {0};
    for (int i = 0; i < sc.samples; ++i) {
        sc.atSample(*m, i);
        m->process(args); args.frame++;
        const int channels = out.getChannels();
        // Bitwise change test so the golden records every distinct output value.
        bool changed = i == 0 || channels != lastChannels;
        for (int c = 0; c < channels; ++c) {
            const float v = out.getVoltage(c);
            if (std::memcmp(&v, &last[c], sizeof v) != 0) changed = true;
            last[c] = v;
        }
        lastChannels = channels;
        if (changed) {
            std::printf("%d %d", i, channels);
            for (int c = 0; c < channels; ++c) std::printf(" %.9g", last[c]);
            std::printf("\n");
        }
    }
    std::printf("L");
    for (int l = 0; l < PolyQuanta::LIGHTS_LEN; ++l) std::printf(" %.9g", m->lights[l].getBrightness());
    std::printf("\nV");
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) std::printf(" %.9g", m->engine.lastOut(c));
    const hi::dsp::GlobalKnobSettings& g = m->settings.globals;
    const hi::dsp::RandomizeSettings& r = m->settings.randomize;
    std::printf("\nK %.9g %.9g %.9g %d %.9g %.9g %.9g %d %.9g %d %d %.9g %.9g %.9g\n",
                m->params[PolyQuanta::GLOBAL_SLEW_PARAM].getValue(), g.slew.a, g.slew.b, (int)g.slew.mode,
                m->params[PolyQuanta::GLOBAL_OFFSET_PARAM].getValue(), g.offset.a, g.offset.b, (int)g.offset.mode,
                r.amount, (int)r.autoOn, (int)r.sync, r.timeFree, r.timeSync, m->params[PolyQuanta::RND_TIME_PARAM].getValue());
    std::printf("E\n");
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
    std::printf("# count and each channel's voltage, after the poly-width ramp, for sample 0 and every sample\n");
    std::printf("# where any of them changes. After the last sample: \"L\" with each light's brightness, green and red\n");
    std::printf("# for channel 1 first; \"V\" with each channel's last output, before the ramp; \"K\" with the Global slew\n");
    std::printf("# knob, its banks a and b and its mode, the same for the Global offset knob, then Randomize's amount,\n");
    std::printf("# Auto, Sync, free time and sync time settings and its Time knob; then \"E\".\n");
    for (const Scenario& sc : scenarios()) runScenario(sc);
    return 0;
}
