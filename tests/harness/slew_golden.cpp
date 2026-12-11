// Writes the slew goldens to stdout from the real PolyQuanta module: one channel's output through
// process() in scenarios that exercise the slew's wiring, and what typing into the rise and fall TIME knobs' fields
// sets. `make -C tests/harness golden` writes build/harness/slew_goldens.txt; the committed copy is
// tests/golden/slew_goldens.txt.
//
// Each scenario runs on a fresh module in 12-EDO C major, Nearest, stickiness 5 cents, with Constant time off unless
// it turns it on, configured before its first process() call. The typed entries run on a new module, as it reads.
#include "harness_common.hpp"
#include <algorithm>
#include <cstring>
#include <functional>

namespace {

const float C3 = -1.f, C4 = 0.f, D4 = 2.f / 12.f, F4 = 5.f / 12.f, E4 = 4.f / 12.f, G4 = 7.f / 12.f, A4 = 9.f / 12.f, C5 = 1.f, A3 = -0.25f;
const float Cs4 = 1.f / 12.f, B4 = 11.f / 12.f;
const float C4Plus110c = 1.1f / 12.f;         // nearest C#4, and in C major D4's
const float C5Plus30c = 1.f + 30.f / 1200.f;  // off the scale
const float kKnob1ms = 0.2f;  // a TIME knob at 0.2 is 1 ms an octave
const float kKnob3ms = 0.3f;  // and at 0.3 3.16 ms an octave
typedef hi::dsp::ChannelKnob K;

struct Scenario {
    const char* name;
    const char* behavior;
    int pos;                                          // 0 = Pre, 1 = Post
    int recorded;                                     // the channel whose output is recorded
    int samples;
    std::function<void(PolyQuanta&)> setup;           // after the scale, before the first process()
    std::function<void(PolyQuanta&, int)> atSample;   // inputs and setting changes for sample i
};

// Knob k of channel c's block set to v.
void setKnob(PolyQuanta& m, int c, int k, float v) { m.params[(size_t)PolyQuanta::blockParam(c, k)].setValue(v); }

// Channel c's rise and fall TIME knobs at `knob`.
void slew(PolyQuanta& m, int c, float knob) { setKnob(m, c, K::RiseTime, knob); setKnob(m, c, K::FallTime, knob); }

// Every channel's rise and fall TIME knobs at `knob`.
void slewAll(PolyQuanta& m, float knob) { for (int c = 0; c < PolyQuanta::kChannels; ++c) slew(m, c, knob); }

// Channel c's Every note or Constant time, for the rise and the fall alike.
void bothWays(bool (&option)[hi::dsp::kSlewDirections], bool on) { option[hi::dsp::kRise] = option[hi::dsp::kFall] = on; }

// Holds each note in turn for n samples.
float noteAt(std::initializer_list<float> notes, int n, int i) {
    int k = i / n;
    for (float v : notes) { if (k-- == 0) return v; }
    return *(notes.end() - 1);
}

std::vector<Scenario> scenarios() {
    const int Post = (int)hi::dsp::QuantizerSettings::Post, Pre = (int)hi::dsp::QuantizerSettings::Pre;
    std::vector<Scenario> s;
    auto steps = [](PolyQuanta& m, int i) {
        m.inputs[PolyQuanta::POLY_INPUT].setVoltage(noteAt({C4, E4, G4, C5, A3}, 50, i), 0);
    };
    s.push_back({"knobs0/Post", "every TIME knob at 0: each note lands on its first sample", Post, 0, 250,
                 [](PolyQuanta&) {}, steps});
    s.push_back({"knobs0/Pre", "every TIME knob at 0: each note lands on its first sample", Pre, 0, 250,
                 [](PolyQuanta&) {}, steps});
    for (int pos : {Post, Pre}) {
        s.push_back({pos == Post ? "load/Post" : "load/Pre",
                     "a fresh module's first call, as when a patch loads, with the TIME knobs above 0: the output starts on its note",
                     pos, 0, 200,
                     [](PolyQuanta& m) { slew(m, 0, kKnob3ms); },
                     [](PolyQuanta& m, int) { m.inputs[PolyQuanta::POLY_INPUT].setVoltage(G4, 0); }});
    }
    s.push_back({"held50/Post", "a 1 ms/oct slew to a held A3, then 50% strength: the output stays on A3", Post, 0, 3360,
                 [](PolyQuanta& m) { slew(m, 0, kKnob1ms); },
                 [](PolyQuanta& m, int i) {
                     if (i == 2880) setKnob(m, 0, K::Strength, 0.5f);
                     m.inputs[PolyQuanta::POLY_INPUT].setVoltage(i < 480 ? C4 : A3, 0);
                 }});
    for (int pos : {Post, Pre}) {
        s.push_back({pos == Post ? "zeroThenUp/Post" : "zeroThenUp/Pre",
                     "the TIME knobs at 0, then raised to 1 ms/oct with the note held: no jump, then a glide from the held note", pos, 0, 1500,
                     [](PolyQuanta&) {},
                     [](PolyQuanta& m, int i) {
                         if (i == 300) slew(m, 0, kKnob1ms);
                         m.inputs[PolyQuanta::POLY_INPUT].setVoltage(i < 100 ? C4 : i < 500 ? G4 : F4, 0);
                     }});
    }
    for (float fade : {0.f, 0.1f}) for (int pos : {Post, Pre}) {
        const bool post = pos == Post;
        const char* name = fade == 0.f ? (post ? "width0ms/Post" : "width0ms/Pre") : (post ? "widthFade/Post" : "widthFade/Pre");
        s.push_back({name,
                     post ? "1 to 2 channels: the new channel starts on its note"
                          : "1 to 2 channels, OCTAVE +1: the new channel starts on its shifted note",
                     pos, 1, fade == 0.f ? 1200 : 11000,
                     [fade, post](PolyQuanta& m) {
                         m.settings.output.fadeSec = fade;
                         slewAll(m, kKnob1ms);
                         if (!post) for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Octave, 1.f);
                     },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                         if (i == 200) in.channels = 2;
                         in.setVoltage(E4, 0); in.setVoltage(G4, 1);
                     }});
    }
    for (int pos : {Post, Pre}) {
        s.push_back({pos == Post ? "widthMidGlide/Post" : "widthMidGlide/Pre",
                     "2 to 3 channels with no fade while channel 1 glides: channel 1 keeps gliding", pos, 0, 500,
                     [](PolyQuanta& m) {
                         m.settings.output.fadeSec = 0.f;
                         m.inputs[PolyQuanta::POLY_INPUT].channels = 2;
                         slewAll(m, kKnob3ms);
                     },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                         if (i == 150) in.channels = 3;
                         in.setVoltage(i < 100 ? C4 : G4, 0); in.setVoltage(E4, 1); in.setVoltage(C5, 2);
                     }});
    }
    for (int pos : {Post, Pre}) {
        const bool post = pos == Post;
        s.push_back({post ? "widthStrumRamp/Post" : "widthStrumRamp/Pre",
                     post ? "start-delay strum, 3 to 2 to 3 channels with no fade: the re-added channel, unquantized on a slow ramp, rejoins on it and follows it at once"
                          : "start-delay strum, OCTAVE +1, 3 to 2 to 3 channels with no fade: the re-added channel, unquantized on a slow ramp, rejoins on it and follows it at once",
                     pos, 2, 600,
                     [post](PolyQuanta& m) {
                         m.settings.output.fadeSec = 0.f;
                         m.settings.strum.enabled = true; m.settings.strum.direction = 0; m.settings.strum.spreadMs = 2.f;  // Up, 2 ms apart
                         m.inputs[PolyQuanta::POLY_INPUT].channels = 3;
                         setKnob(m, 2, K::Strength, 0.f);          // so the output shows the ramp, not its note
                         slewAll(m, kKnob1ms);
                         if (!post) for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Octave, 1.f);
                     },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                         if (i == 200) in.channels = 2;
                         if (i == 300) in.channels = 3;
                         // Channel 3 last played G4; it rejoins on a ramp slower than strum's change threshold,
                         // so only a stale change detector could start a delay
                         in.setVoltage(C4, 0); in.setVoltage(E4, 1); in.setVoltage(i < 200 ? G4 : C5 + 5e-5f * (float)(i - 200), 2);
                     }});
        s.push_back({post ? "widthStrumReadded/Post" : "widthStrumReadded/Pre",
                     post ? "start-delay strum, 3 to 2 to 3 channels with no fade: the re-added channel holds its quantized note through its delay"
                          : "start-delay strum, OCTAVE +1, 3 to 2 to 3 channels with no fade: the re-added channel holds its shifted note through its delay",
                     pos, 2, 900,
                     [post](PolyQuanta& m) {
                         m.settings.output.fadeSec = 0.f;
                         m.settings.strum.enabled = true; m.settings.strum.direction = 0; m.settings.strum.spreadMs = 2.f;  // Up, 2 ms apart
                         m.inputs[PolyQuanta::POLY_INPUT].channels = 3;
                         slewAll(m, kKnob1ms);
                         if (!post) for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Octave, 1.f);
                     },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                         if (i == 400) in.channels = 2;   // channel 3's strum delay is still counting
                         if (i == 600) in.channels = 3;
                         const bool second = i >= 300;
                         in.setVoltage(second ? D4 : C4, 0); in.setVoltage(second ? F4 : E4, 1);
                         in.setVoltage(i < 300 ? G4 : i < 600 ? A4 : C5Plus30c, 2);
                     }});
    }
    for (int pos : {Post, Pre}) {
        s.push_back({pos == Post ? "strumRamp/Post" : "strumRamp/Pre",
                     "start-delay strum: a settled channel, unquantized, whose input starts a slow ramp follows it at once",
                     pos, 2, 700,
                     [](PolyQuanta& m) {
                         m.settings.strum.enabled = true; m.settings.strum.direction = 0; m.settings.strum.spreadMs = 2.f;  // Up, 2 ms apart
                         m.inputs[PolyQuanta::POLY_INPUT].channels = 3;
                         setKnob(m, 2, K::Strength, 0.f);
                         slewAll(m, kKnob1ms);
                     },
                     [](PolyQuanta& m, int i) {
                         auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                         // A ramp slower than strum's change threshold, from sample 400
                         in.setVoltage(C4, 0); in.setVoltage(E4, 1); in.setVoltage(C5 + 5e-5f * (float)(i < 400 ? 0 : i - 400), 2);
                     }});
    }
    s.push_back({"strumOctave/Pre",
                 "start-delay strum, OCTAVE +1: a glide that passes its unshifted target keeps gliding",
                 Pre, 1, 600,
                 [](PolyQuanta& m) {
                     m.settings.strum.enabled = true; m.settings.strum.direction = 0; m.settings.strum.spreadMs = 2.f;  // Up, 2 ms apart
                     m.inputs[PolyQuanta::POLY_INPUT].channels = 2;
                     slewAll(m, kKnob1ms);
                     for (int c = 0; c < PolyQuanta::kChannels; ++c) setKnob(m, c, K::Octave, 1.f);
                 },
                 [](PolyQuanta& m, int i) {
                     auto& in = m.inputs[PolyQuanta::POLY_INPUT];
                     // C3 plays C4; G4 then glides from C4 to G5, through G4's own 0.583 V
                     in.setVoltage(C4, 0); in.setVoltage(i < 100 ? C3 : G4, 1);
                 }});

    // The slew options (Slew options in docs/design.md), at 3.16 ms an octave, 152 samples
    s.push_back({"everyNote/Post",
                 "Every note both ways: C4 to C5 plays every semitone; C#4 from C5 plays every semitone down to D4 and lands there; "
                 "from 110 cents, which plays D4, G4 plays every semitone from D4 up",
                 Post, 0, 1000,
                 [](PolyQuanta& m) { slew(m, 0, kKnob3ms); bothWays(m.settings.channels[0].everyNote, true); },
                 [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::POLY_INPUT].setVoltage(noteAt({C4, C5, Cs4, C4Plus110c, G4}, 200, i), 0); }});
    for (int pos : {Post, Pre}) {
        s.push_back({pos == Post ? "constantTime/Post" : "constantTime/Pre",
                     "Constant time both ways, rise curve 0.6 and fall -0.6: C4 to C5 and C5 to B4 each take 152 samples along the rise "
                     "and fall curves; E4 midway through the glide to A3 starts a new glide from the output, which takes 152 samples too",
                     pos, 0, 1000,
                     [](PolyQuanta& m) {
                         slew(m, 0, kKnob3ms);
                         setKnob(m, 0, K::RiseCurve, 0.6f);
                         setKnob(m, 0, K::FallCurve, -0.6f);
                         bothWays(m.settings.channels[0].constantTime, true);
                     },
                     [](PolyQuanta& m, int i) {
                         m.inputs[PolyQuanta::POLY_INPUT].setVoltage(i < 50 ? C4 : i < 250 ? C5 : i < 450 ? B4 : i < 520 ? A3 : E4, 0);
                     }});
    }
    s.push_back({"constantTimeRamps/Post",
                 "Constant time both ways at 0% strength: a ramp at 30 V/s passes straight through; one at 50 V/s glides behind it, "
                 "and catches up once it stops",
                 Post, 0, 900,
                 [](PolyQuanta& m) {
                     slew(m, 0, kKnob3ms);
                     bothWays(m.settings.channels[0].constantTime, true);
                     setKnob(m, 0, K::Strength, 0.f);
                 },
                 [](PolyQuanta& m, int i) {
                     const float slow = 30.f / 48000.f * (float)std::min(std::max(i - 50, 0), 300);
                     const float fast = 50.f / 48000.f * (float)std::min(std::max(i - 400, 0), 300);
                     m.inputs[PolyQuanta::POLY_INPUT].setVoltage(slow + fast, 0);
                 }});
    s.push_back({"everyNoteConstantTime/Post",
                 "Every note and Constant time both ways: C4 to E4 and E4 to C5 each play every semitone over 152 samples",
                 Post, 0, 600,
                 [](PolyQuanta& m) {
                     slew(m, 0, kKnob3ms);
                     bothWays(m.settings.channels[0].everyNote, true);
                     bothWays(m.settings.channels[0].constantTime, true);
                 },
                 [](PolyQuanta& m, int i) { m.inputs[PolyQuanta::POLY_INPUT].setVoltage(noteAt({C4, E4, C5}, 200, i), 0); }});
    return s;
}

void runScenario(const Scenario& sc) {
    PolyQuanta* m = new PolyQuanta();
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    // Mark the ports patched the way the engine does (see harness_common.hpp); 1 channel.
    m->inputs[PolyQuanta::POLY_INPUT].channels = 1;
    m->outputs[PolyQuanta::POLY_OUTPUT].channels = 1;
    setTuning(*m, [](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningEdo; t.edo = 12; t.rootNote = 0; t.mask = maskFrom(12, {0, 2, 4, 5, 7, 9, 11});
    });
    hi::dsp::QuantizerSettings& q = m->settings.quantizer;
    q.position = sc.pos; q.roundMode = 1; q.stickinessCents = 5.f;
    // The follower, which the scenarios record; a scenario of the slew options turns Constant time on itself
    for (hi::dsp::ChannelSettings& c : m->settings.channels) bothWays(c.constantTime, false);
    sc.setup(*m);
    std::printf("S %s %d %s\n", sc.name, sc.samples, sc.behavior);
    float last = 0.f;
    for (int i = 0; i < sc.samples; ++i) {
        sc.atSample(*m, i);
        m->process(args); args.frame++;
        const float out = m->engine.lastOut(sc.recorded);
        // Bitwise change test so the golden records every distinct output value.
        if (i == 0 || std::memcmp(&out, &last, sizeof out) != 0) std::printf("%d %.9g\n", i, out);
        last = out;
    }
    std::printf("E\n");
    delete m;
}

// Types each entry into a TIME knob's field set to 0.5 first, and records the knob and its menu line, "label: number
// unit"; then records the menu line at knob positions near 0.
void typedEntries(const char* field, int paramId) {
    PolyQuanta* m = new PolyQuanta();
    rack::engine::ParamQuantity* q = m->paramQuantities[paramId];
    std::printf("Q %s\n", field);
    for (const char* typed : {"5 ms", "250ms", "0.5", "5", "0"}) {
        q->setValue(0.5f);
        q->setDisplayValueString(typed);
        std::printf("T \"%s\" %.6g \"%s\"\n", typed, q->getValue(), q->getString().c_str());
    }
    for (float knob : {0.f, 0.001f, 0.06f}) {
        q->setValue(knob);
        std::printf("K %.6g \"%s\"\n", knob, q->getString().c_str());
    }
    std::printf("E\n");
    delete m;
}

} // namespace

int main() {
    initRackContext();
    std::printf("# PolyQuanta slew goldens.\n");
    std::printf("# Written by tests/harness/slew_golden.cpp from the real module (plugin float flags).\n");
    std::printf("# Scenarios: 12-EDO C major, Nearest, stickiness 5 cents, settings in slew_golden.cpp.\n");
    std::printf("# Block: \"S <name> <samples> <behavior>\", then \"<sample> <out V>\" for sample 0 and every\n");
    std::printf("# sample where the recorded channel's output, before the poly-width fade, changes, then \"E\".\n");
    std::printf("# Typed entries: \"Q <field>\", then \"T <typed> <knob> <menu line>\" from a knob at 0.5, and\n");
    std::printf("# \"K <knob> <menu line>\" near 0, then \"E\".\n");
    for (const Scenario& sc : scenarios()) runScenario(sc);
    typedEntries("rise", PolyQuanta::blockParam(0, K::RiseTime));
    typedEntries("fall", PolyQuanta::blockParam(0, K::FallTime));
    return 0;
}
