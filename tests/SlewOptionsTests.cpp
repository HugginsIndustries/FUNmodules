// Tests of the slew options through the engine, hi::dsp::QuantaEngine (Slew options in docs/design.md).
// Every note, in Slew → Quantize: a glide plays every note of the tuning, equal or unequal, at every shape, between the
// note it leaves and the scale note it lands on, never stepping back or past it, and its landing follows the target, the
// scale latch, the round mode and the stickiness; once caught up a channel plays exactly what it plays with Every note
// off, Directional's 10 ms neighbour included; a slow LFO the slew follows exactly plays scale notes only; a start-delay
// strum holds the note and then glides; turned on again mid-glide it starts from the note playing; each direction's sets
// only its own direction's glides, and a glide that turns back into a direction with it on picks up from the note
// playing; and Quantize → Slew ignores it.
// Constant time: a move of any distance takes the slew's time in both signal chains at every shape, across a strum
// delay too, a channel a width change adds starts on its note, a slow ramp passes straight through, and with Every note
// a glide passes every note in that time. The slew stage's own tests are in tests/SlewTests.cpp.
#include "../src/core/QuantaEngine.hpp"
#include "TuningLookups.hpp"
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Slew options test failed: %s\n", what.c_str()); ++failures; }
}

const int kRate = 48000;
using Knob = hi::dsp::ChannelKnob;
const std::vector<uint8_t> kMajor = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};

float noRandom() { return 0.f; }

// An engine on 12-EDO C major, or the table given, Nearest, stickiness 5 cents, in Slew → Quantize, with each
// channel's rise and fall TIME knobs at 100 ms an octave, Constant time off, so the slew is the follower unless a test
// turns it on, and the CURVE knobs at 0, on `channels` channels.
struct Rig {
    hi::dsp::QuantaSettings s;
    hi::dsp::QuantizerTables tables;
    hi::dsp::QuantaEngine engine{noRandom, hi::dsp::kChannelCount};
    hi::dsp::QuantaEngine::Inputs in;
    hi::dsp::QuantaEngine::Outputs out;

    explicit Rig(const hi::dsp::TuningTable& table = hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0), int channels = 1)
        : tables(hi::dsp::quantizerTables(table)) {
        s.quantizer.roundMode = 1;
        constantTime(false);
        in.autoWidth = channels;
        for (int c = 0; c < hi::dsp::kChannelCount; ++c)
            in.knob[c][Knob::RiseTime] = in.knob[c][Knob::FallTime] = hi::dsp::glide::secToKnob(0.1f);
        in.sampleTime = 1.f / (float)kRate;
        in.sampleRate = (float)kRate;
    }
    // Every note or Constant time for both directions, or for the rise and the fall apart, on every channel
    void everyNote(bool on) { everyNote(on, on); }
    void everyNote(bool rise, bool fall) {
        for (hi::dsp::ChannelSettings& c : s.channels) { c.everyNote[hi::dsp::kRise] = rise; c.everyNote[hi::dsp::kFall] = fall; }
    }
    void constantTime(bool on) {
        for (hi::dsp::ChannelSettings& c : s.channels) c.constantTime[hi::dsp::kRise] = c.constantTime[hi::dsp::kFall] = on;
    }
    // Both CURVE knobs of every channel
    void shape(float shape) {
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) in.knob[c][Knob::RiseCurve] = in.knob[c][Knob::FallCurve] = shape;
    }
    // One sample with every channel's input at v; returns channel c's output.
    float step(float v, int c = 0) {
        for (int k = 0; k < hi::dsp::kChannelCount; ++k) in.in[k] = v;
        engine.process(s, tables, in, out);
        return out.volts[c];
    }
};

// Holds `from` for 200 ms, then moves to `to` for `seconds`, and returns the notes channel c plays from the hold's
// last, each once, in order.
std::vector<float> notesOf(Rig& r, float from, float to, float seconds = 0.3f, int c = 0) {
    float y = 0.f;
    for (int i = 0; i < kRate / 5; ++i) y = r.step(from, c);
    std::vector<float> notes{y};
    for (int i = 0; i < (int)(seconds * kRate); ++i) {
        y = r.step(to, c);
        if (y != notes.back()) notes.push_back(y);
    }
    return notes;
}

// The 12-EDO notes `semitones` above C4, in volts.
std::vector<float> semitones(std::initializer_list<int> list) {
    std::vector<float> out;
    for (int s : list) out.push_back((float)s / 12.f);
    return out;
}
std::vector<float> semitoneRange(int from, int to) {
    std::vector<float> out;
    for (int s = from; from <= to ? s <= to : s >= to; s += from <= to ? 1 : -1) out.push_back((float)s / 12.f);
    return out;
}

bool sameNotes(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (std::fabs(a[i] - b[i]) > 1e-6f) return false;
    return true;
}

std::string shapeName(float shape) { return " at a shape of " + std::to_string((int)shape); }

// A glide from C4 to C5 in C major plays every semitone in order, up and down, at shapes -1, 0 and 1, and lands on the
// scale's C; with Every note off it plays the scale's notes.
void testEveryNotePassesEveryNote() {
    for (float shape : {-1.f, 0.f, 1.f}) {
        Rig up; up.everyNote(true); up.shape(shape);
        check(sameNotes(notesOf(up, 0.f, 1.f), semitoneRange(0, 12)), "C4 to C5 plays every semitone and lands on C5" + shapeName(shape));
        Rig down; down.everyNote(true); down.shape(shape);
        check(sameNotes(notesOf(down, 1.f, 0.f), semitoneRange(12, 0)), "C5 to C4 plays every semitone and lands on C4" + shapeName(shape));
        Rig off; off.shape(shape);
        check(sameNotes(notesOf(off, 0.f, 1.f), semitones({0, 2, 4, 5, 7, 9, 11, 12})), "with Every note off, C4 to C5 plays C major" + shapeName(shape));
    }
}

// In an unequal tuning a glide plays the tuning's own notes: 5-limit just major from C4 to G4 plays each of its notes
// from 1/1 to 3/2 in order, the 16/15, 6/5 and 45/32 outside the scale included.
void testEveryNoteInAnUnequalTuning() {
    const hi::dsp::TuningTable table = hi::dsp::unequalTable(pqtests::builtIn("5-limit just"), 0, kMajor.data(), 12);
    Rig r(table);
    r.everyNote(true);
    const float g4 = hi::dsp::noteVolts({7, 0}, table);
    std::vector<float> want;
    for (int e = 0; e <= 7; ++e) want.push_back(hi::dsp::noteVolts({e, 0}, table));
    check(sameNotes(notesOf(r, 0.f, g4), want), "5-limit just major from C4 to G4 plays each of the tuning's 8 notes from 1/1 to 3/2");
    Rig down(table);
    down.everyNote(true);
    std::vector<float> across;
    for (int number = 4; number >= -3; --number) across.push_back(hi::dsp::noteVolts(hi::dsp::noteOfNumber(number, table), table));
    check(sameNotes(notesOf(down, across.front(), across.back()), across),
          "5-limit just major from E4 down to A3 plays each of the tuning's notes across the period below");
}

// The glide never steps back from the note playing and never passes the scale note the input quantizes to, in C major:
// C#4 from E4, which lands on D4, plays E D# D, never C#; and from a rest on 110 cents, which plays D4, a move to G4
// plays D D# E F F# G, never the C# 110 cents is nearest. Up's and Down's landing is their neighbour, which the glide
// reaches through every note: with Up, 290 cents from C4 plays C# D D# and lands on E; with Down, 110 cents from E4
// plays D# D C# and lands on C.
void testEveryNoteStaysBetweenItsScaleNotes() {
    Rig toCs; toCs.everyNote(true);
    check(sameNotes(notesOf(toCs, 4.f / 12.f, 1.f / 12.f), semitones({4, 3, 2})), "C#4 from E4 plays E4 D#4 D4 and lands on D4, never passing it");
    Rig fromOff; fromOff.everyNote(true);
    for (int i = 0; i < kRate / 5; ++i) fromOff.step(4.f / 12.f);
    check(sameNotes(notesOf(fromOff, 1.1f / 12.f, 7.f / 12.f), semitones({2, 3, 4, 5, 6, 7})),
          "from a rest on 110 cents, playing D4, G4 plays D4 to G4, never stepping back to C#4");
    Rig up; up.everyNote(true); up.s.quantizer.roundMode = 2;
    check(sameNotes(notesOf(up, 0.f, 2.9f / 12.f), semitones({0, 1, 2, 3, 4})), "with Up, 290 cents from C4 plays every note to its landing, E4");
    Rig down; down.everyNote(true); down.s.quantizer.roundMode = 3;
    check(sameNotes(notesOf(down, 4.f / 12.f, 1.1f / 12.f), semitones({4, 3, 2, 1, 0})), "with Down, 110 cents from E4 plays every note to its landing, C4");
}

// Plays `from` until channel 1 plays `until`, then returns the notes it plays for `to` over 300 ms, from `until`'s on;
// empty if it never played `until`.
std::vector<float> notesFrom(Rig& r, float from, float until, float to) {
    int n = 0;
    while (r.step(from) != until) if (++n > kRate) return {};
    std::vector<float> notes{until};
    for (int i = 0; i < kRate * 3 / 10; ++i) {
        const float y = r.step(to);
        if (y != notes.back()) notes.push_back(y);
    }
    return notes;
}

// With Directional, the default round mode, the glide passes every note to D4 for C#4 from E4, and once the slew has
// caught up Directional's neighbour, C4, follows for its 10 ms before D4, as it does with Every note off: E D# D C D
// against E D C D.
void testDirectionalLanding() {
    for (bool on : {true, false}) {
        Rig r; r.everyNote(on); r.s.quantizer.roundMode = 0;
        const std::vector<float> notes = notesOf(r, 4.f / 12.f, 1.f / 12.f);
        check(sameNotes(notes, on ? semitones({4, 3, 2, 0, 2}) : semitones({4, 2, 0, 2})),
              std::string("with Directional, C#4 from E4 plays ") + (on ? "E4 D#4 D4, then C4 for 10 ms and D4" : "E4 D4 C4 D4 with Every note off"));
    }
}

// The landing follows the target, the scale latch as the glide goes, and a change of round mode or stickiness, each of
// which can change it while the others stay. 302 cents from C4, past D and E's midpoint by less than the stickiness, lands on
// D4, the scale latch's note once it reaches D, and plays C C# D. C3 picked while a glide from C4 to C5 plays C#4, which
// the scale latch hasn't left C4 for, glides back down through C4 to C3. With Up, 290 cents from C4 heads for E4, and
// Nearest picked once the output plays D#4 lands on D4 at once. 302 cents from C4 with no stickiness plays every
// semitone to E4, but 20 cents of stickiness picked once the output plays D4 holds it on D4.
void testLandingFollowsTheLatch() {
    Rig r; r.everyNote(true);
    check(sameNotes(notesOf(r, 0.f, 3.02f / 12.f), semitones({0, 1, 2})), "302 cents from C4 plays C4 C#4 D4 and lands on D4");
    Rig back; back.everyNote(true);
    for (int i = 0; i < kRate / 5; ++i) back.step(0.f);
    check(sameNotes(notesFrom(back, 1.f, 1.f / 12.f, -1.f), semitoneRange(1, -12)),
          "C3 picked while a glide to C5 plays C#4 glides back through every semitone from C#4 to C3");
    Rig up; up.everyNote(true); up.s.quantizer.roundMode = 2;
    for (int i = 0; i < kRate / 5; ++i) up.step(0.f);
    int n = 0;
    while (up.step(2.9f / 12.f) != 3.f / 12.f && n < kRate) ++n;
    up.s.quantizer.roundMode = 1;
    bool onD = true;
    for (int i = 0; i < kRate / 5; ++i) onD = onD && up.step(2.9f / 12.f) == 2.f / 12.f;
    check(n < kRate && onD, "Nearest picked mid-glide, once the output plays D#4, lands on D4 at once");
    Rig none; none.everyNote(true); none.s.quantizer.stickinessCents = 0.f;
    check(sameNotes(notesOf(none, 0.f, 3.02f / 12.f), semitoneRange(0, 4)), "with no stickiness, 302 cents from C4 plays every semitone to E4");
    Rig raised; raised.everyNote(true); raised.s.quantizer.stickinessCents = 0.f;
    for (int i = 0; i < kRate / 5; ++i) raised.step(0.f);
    n = 0;
    while (raised.step(3.02f / 12.f) != 2.f / 12.f && n < kRate) ++n;
    raised.s.quantizer.stickinessCents = 20.f;
    onD = true;
    for (int i = 0; i < kRate / 5; ++i) onD = onD && raised.step(3.02f / 12.f) == 2.f / 12.f;
    check(n < kRate && onD, "20 cents of stickiness picked mid-glide, once the output plays D4, holds 302 cents on D4 without playing D#4");
}

// Once caught up, a channel plays exactly what it plays with Every note off, at every round mode and stickiness: random
// inputs within ±1 V, on the scale or off it, each held 250 ms, which a 100 ms/oct slew catches up with within 200 ms,
// play the same on every sample of each hold's last 40 ms, while the glides differ.
void testCaughtUpPlaysAsOff() {
    for (int mode = 0; mode < 4; ++mode)
        for (float stickiness : {0.f, 5.f, 20.f}) {
            Rig on, off;
            on.everyNote(true);
            for (Rig* r : {&on, &off}) { r->s.quantizer.roundMode = mode; r->s.quantizer.stickinessCents = stickiness; }
            std::mt19937 rng(11);
            std::uniform_real_distribution<float> volts(-1.f, 1.f);
            bool same = true, glidesDiffer = false;
            for (int hold = 0; hold < 200; ++hold) {
                const float v = hold % 3 == 0 ? std::round(volts(rng) * 12.f) / 12.f : volts(rng);
                for (int i = 0; i < kRate / 4; ++i) {
                    const float a = on.step(v), b = off.step(v);
                    if (i >= kRate / 4 - kRate / 25) same = same && a == b;
                    else glidesDiffer = glidesDiffer || a != b;
                }
            }
            const std::string where = " with round mode " + std::to_string(mode) + " and stickiness " + std::to_string((int)stickiness);
            check(same, "once caught up, Every note plays exactly what Every note off plays" + where);
            check(glidesDiffer, "while gliding, Every note plays notes Every note off doesn't" + where);
        }
}

// A slow LFO the slew follows exactly plays only scale notes at a shape of 0 and fully right, while fully left the slew
// trails it, so it plays notes outside the scale too: 0.2 Hz, ±0.5 V, at 100 ms an octave, for 5 s.
void testSlowLfo() {
    const double pi = 3.14159265358979;
    for (float shape : {-1.f, 0.f, 1.f}) {
        Rig r;
        r.everyNote(true);
        r.shape(shape);
        bool onlyScale = true;
        for (int i = 0; i < 5 * kRate; ++i) {
            const float y = r.step((float)(0.5 * std::sin(2.0 * pi * 0.2 * i / kRate)));
            const int semitone = ((int)std::lround(y * 12.f) % 12 + 12) % 12;
            onlyScale = onlyScale && kMajor[(size_t)semitone];
        }
        if (shape < 0.f) check(!onlyScale, "fully left the slew trails a slow LFO, which plays notes outside the scale");
        else check(onlyScale, "a slow LFO the slew follows exactly plays only scale notes" + shapeName(shape));
    }
}

// Each direction's Every note sets only its own direction's glides: with only the rise's on, C4 to C5 plays every
// semitone while C5 to C4 plays C major, and with only the fall's on, the other way round, at shapes -1, 0 and 1.
void testEveryNotePerDirection() {
    const std::vector<float> majorUp = semitones({0, 2, 4, 5, 7, 9, 11, 12});
    const std::vector<float> majorDown(majorUp.rbegin(), majorUp.rend());
    for (float shape : {-1.f, 0.f, 1.f}) {
        Rig riseUp; riseUp.everyNote(true, false); riseUp.shape(shape);
        check(sameNotes(notesOf(riseUp, 0.f, 1.f), semitoneRange(0, 12)), "with the rise's on, C4 to C5 plays every semitone" + shapeName(shape));
        Rig riseDown; riseDown.everyNote(true, false); riseDown.shape(shape);
        check(sameNotes(notesOf(riseDown, 1.f, 0.f), majorDown), "with only the rise's on, C5 to C4 plays C major" + shapeName(shape));
        Rig fallDown; fallDown.everyNote(false, true); fallDown.shape(shape);
        check(sameNotes(notesOf(fallDown, 1.f, 0.f), semitoneRange(12, 0)), "with the fall's on, C5 to C4 plays every semitone" + shapeName(shape));
        Rig fallUp; fallUp.everyNote(false, true); fallUp.shape(shape);
        check(sameNotes(notesOf(fallUp, 0.f, 1.f), majorUp), "with only the fall's on, C4 to C5 plays C major" + shapeName(shape));
    }
}

// A glide that turns into a direction with Every note off plays the scale's notes, and turning back picks up from the
// note playing: with only the rise's on, a glide from C4 to C5 turned down to C3 once it plays E4 plays E4 D4 C4 B3 A3,
// and turned up to G4 once it plays A3 plays every semitone from A3 to G4, where a glide kept from E4 would jump to it.
void testEveryNoteTurnsAround() {
    Rig r; r.everyNote(true, false);
    for (int i = 0; i < kRate / 5; ++i) r.step(0.f);
    int n = 0;
    while (r.step(1.f) != 4.f / 12.f && n < kRate) ++n;
    std::vector<float> down{4.f / 12.f};
    int m = 0;
    while (down.back() != -3.f / 12.f && m < kRate) {
        const float y = r.step(-1.f);
        if (y != down.back()) down.push_back(y);
        ++m;
    }
    check(n < kRate && sameNotes(down, semitones({4, 2, 0, -1, -3})), "turned down with the fall's off, the glide plays E4 D4 C4 B3 A3");
    std::vector<float> up{-3.f / 12.f};
    for (int i = 0; i < kRate * 3 / 10; ++i) {
        const float y = r.step(7.f / 12.f);
        if (y != up.back()) up.push_back(y);
    }
    check(sameNotes(up, semitoneRange(-3, 7)), "turned back up, the glide plays every semitone from A3 to G4");
}

// A start delay holds an Every note glide only while it's unbroken: with only the rise's on and a 50 ms Up strum, channel
// 2 glides from C4 to C5, falls through the scale with the fall's off, and gets G4 while playing E4; after its delay it
// plays E4 F4 F#4 G4, each note a note change, where a hold that revived the rise's glide would jump to G4 once.
void testStrumHoldAfterBrokenGlide() {
    Rig r(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0), 2);
    r.everyNote(true, false);
    r.s.strum.enabled = true;
    r.s.strum.direction = 0;
    r.s.strum.spreadMs = 50.f;
    for (int i = 0; i < kRate / 5; ++i) r.step(0.f, 1);
    for (int i = 0; i < kRate / 2; ++i) r.step(1.f, 1);                  // up to C5 and settled
    int n = 0;
    while (r.step(0.f, 1) != 4.f / 12.f && n < kRate) ++n;               // falling, until it plays E4
    std::vector<float> notes{4.f / 12.f};
    int changes = 0;
    for (int i = 0; i < kRate / 5; ++i) {
        const float y = r.step(7.f / 12.f, 1);
        changes += r.out.noteChanged[1] ? 1 : 0;
        if (y != notes.back()) notes.push_back(y);
    }
    check(n < kRate && sameNotes(notes, semitoneRange(4, 7)),
          "G4 while falling through E4 with the fall's off plays E4 F4 F#4 G4 after channel 2's delay");
    check(changes == 3, "and each of F4, F#4 and G4 is a note change: " + std::to_string(changes));
}

// Every note turned on mid-glide starts from the note playing, however it was off: with Every note on, C6 held, then
// Every note off, or the chain switched to Quantize → Slew, while the input moves to C4 and the slew catches up, then
// back on while a glide from C4 to G4 plays E4, plays E4 F4 F#4 G4, where a note kept from C6 would jump to G4.
void testEveryNoteTurnedOnMidGlide() {
    for (bool viaChain : {false, true}) {
        const std::string how = viaChain ? " after Quantize → Slew" : " after Every note off";
        Rig r; r.everyNote(true);
        for (int i = 0; i < kRate / 5; ++i) r.step(2.f);
        if (viaChain) r.s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
        else r.everyNote(false);
        for (int i = 0; i < kRate / 2; ++i) r.step(0.f);
        int n = 0;
        while (r.step(7.f / 12.f) < 4.f / 12.f && n < kRate) ++n;
        if (viaChain) r.s.quantizer.position = hi::dsp::QuantizerSettings::Post;
        else r.everyNote(true);
        std::vector<float> notes;
        for (int i = 0; i < kRate / 5; ++i) {
            const float y = r.step(7.f / 12.f);
            if (notes.empty() || y != notes.back()) notes.push_back(y);
        }
        check(n < kRate && sameNotes(notes, semitoneRange(4, 7)), "Every note on again mid-glide plays E4 F4 F#4 G4" + how);
    }
}

// A start-delay strum holds the note and then glides through every note, carrying on from where it was if the delay came
// mid-glide: with Up at 50 ms, channel 2 holds C4 for its 50 ms and then plays C#4 D4 D#4 E4 on its way to E4.
void testStrumHoldsThenGlides() {
    Rig r(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0), 2);
    r.everyNote(true);
    r.s.strum.enabled = true;
    r.s.strum.direction = 0;
    r.s.strum.spreadMs = 50.f;
    for (int i = 0; i < kRate / 5; ++i) r.step(0.f, 1);
    bool held = true;
    for (int i = 0; i < kRate / 20 - 1; ++i) held = held && r.step(4.f / 12.f, 1) == 0.f;
    check(held, "channel 2 holds C4 through its 50 ms start delay");
    std::vector<float> notes{0.f};
    for (int i = 0; i < kRate / 5; ++i) {
        const float y = r.step(4.f / 12.f, 1);
        if (y != notes.back()) notes.push_back(y);
    }
    check(sameNotes(notes, semitoneRange(0, 4)), "after its start delay channel 2 plays every semitone from C4 to E4");

    // A new note mid-glide: channel 2, gliding from C4 to G4 and playing D#4 a little below D# and E's midpoint, where
    // the scale's nearest note is D4, gets B4, holds D#4 through its delay, then glides on from D#4 to B4
    Rig mid(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0), 2);
    mid.everyNote(true);
    mid.s.strum.enabled = true;
    mid.s.strum.direction = 0;
    mid.s.strum.spreadMs = 50.f;
    for (int i = 0; i < kRate / 5; ++i) mid.step(0.f, 1);
    int n = 0;
    while (mid.step(7.f / 12.f, 1) != 3.f / 12.f && n < kRate) ++n;
    for (int i = 0; i < 20; ++i) mid.step(7.f / 12.f, 1);
    std::vector<float> after{3.f / 12.f};
    for (int i = 0; i < kRate / 5; ++i) {
        const float y = mid.step(11.f / 12.f, 1);
        if (y != after.back()) after.push_back(y);
    }
    check(n < kRate && sameNotes(after, semitoneRange(3, 11)), "a new note mid-glide holds D#4 through channel 2's delay, then glides on from D#4");

    // The glide carries on from where it was: with Up, a new note while channel 2 plays D#4 at 260 cents, where the
    // scale's Up note is E4, holds D#4 through the delay and on until the slew passes 300 cents, 160 samples later
    Rig up(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0), 2);
    up.everyNote(true);
    up.s.quantizer.roundMode = 2;
    up.s.strum.enabled = true;
    up.s.strum.direction = 0;
    up.s.strum.spreadMs = 50.f;
    for (int i = 0; i < kRate / 5; ++i) up.step(0.f, 1);
    n = 0;
    while (up.step(7.f / 12.f, 1) != 3.f / 12.f && n < kRate) ++n;
    for (int i = 0; i < 240; ++i) up.step(7.f / 12.f, 1);
    int onDs = 0;
    while (up.step(11.f / 12.f, 1) == 3.f / 12.f && onDs < kRate) ++onDs;
    check(n < kRate && onDs > 2500 && onDs < 2700, "with Up, a new note mid-glide plays D#4 through the delay and on until the slew "
          "passes 300 cents, for " + std::to_string(onDs) + " samples");
}

// In Quantize → Slew, Every note changes nothing: held notes, on the scale and off it, and a slow LFO play the same on
// every sample with it on and off.
void testPreIgnoresEveryNote() {
    const double pi = 3.14159265358979;
    Rig on, off;
    on.everyNote(true);
    for (Rig* r : {&on, &off}) r->s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    bool same = true;
    for (float v : {0.f, 1.f, 1.1f / 12.f, 7.f / 12.f, -0.5f, 4.f / 12.f})
        for (int i = 0; i < kRate / 5; ++i) same = same && on.step(v) == off.step(v);
    for (int i = 0; i < 2 * kRate; ++i) {
        const float v = (float)(0.5 * std::sin(2.0 * pi * 0.5 * i / kRate));
        same = same && on.step(v) == off.step(v);
    }
    check(same, "in Quantize → Slew, Every note on plays exactly what it plays off");
}

// Constant time across a start-delay strum and a channel added by a width change: with Up at 50 ms, channel 2 holds C4
// for its delay and then glides to C5 over the whole 100 ms, 4,800 samples from its first move; and a second channel
// the input adds without a fade starts on its note rather than gliding up from 0 V. In Quantize → Slew, which slews the
// note.
void testConstantTimeStrumAndWidth() {
    Rig r(hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 12, 0), 2);
    r.constantTime(true);
    r.s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    r.s.strum.enabled = true;
    r.s.strum.direction = 0;
    r.s.strum.spreadMs = 50.f;
    for (int i = 0; i < kRate / 5; ++i) r.step(0.f, 1);
    int moved = -1, landed = -1;
    for (int i = 1; i <= 8000 && landed < 0; ++i) {
        const float y = r.step(1.f, 1);
        if (moved < 0 && y != 0.f) moved = i;
        if (y == 1.f) landed = i;
    }
    check(moved >= 2400 && landed - moved + 1 == 4800, "with Constant time, channel 2 holds C4 through its 50 ms delay and then glides "
          "to C5 over 100 ms, from sample " + std::to_string(moved) + " to " + std::to_string(landed));
    Rig w;
    w.constantTime(true);
    w.s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    w.s.output.fadeSec = 0.f;
    for (int i = 0; i < kRate / 5; ++i) w.step(1.f);
    w.in.autoWidth = 2;
    check(w.step(1.f, 1) == 1.f, "with Constant time, a channel a width change adds starts on its note");
}

// With Constant time on, a move of any distance takes the slew's time, at shapes -1, 0 and 1, in both signal chains: an
// octave and a semitone, up and down, each land on the 4,800th sample at 100 ms. Slew → Quantize at 0% strength plays
// the slew's output, and Quantize → Slew slews the note.
void testConstantTimeInBothChains() {
    for (int pos : {(int)hi::dsp::QuantizerSettings::Post, (int)hi::dsp::QuantizerSettings::Pre})
        for (float shape : {-1.f, 0.f, 1.f})
            for (float to : {1.f, 1.f / 12.f, -1.f, -1.f / 12.f}) {
                Rig r(hi::dsp::makeEqualTable(12, 1200.0, nullptr, 0, 0));
                r.constantTime(true);
                r.shape(shape);
                r.s.quantizer.position = pos;
                if (pos == (int)hi::dsp::QuantizerSettings::Post) r.in.knob[0][Knob::Strength] = 0.f;
                for (int i = 0; i < kRate / 5; ++i) r.step(0.f);
                int landed = -1;
                for (int i = 1; i <= 6000 && landed < 0; ++i) if (r.step(to) == to) landed = i;
                check(landed == 4800, std::string(pos == (int)hi::dsp::QuantizerSettings::Post ? "Slew → Quantize" : "Quantize → Slew") +
                      ": a move of " + std::to_string(to) + " V lands at the slew's time" + shapeName(shape) + ", not sample " + std::to_string(landed));
            }
}

// With Constant time on, a ramp at 30 V/s passes straight through the slew, and one at 50 V/s glides: in Slew →
// Quantize at 0% strength, which plays the slew's output.
void testConstantTimeRamps() {
    for (float rate : {30.f, 50.f}) {
        Rig r;
        r.constantTime(true);
        r.in.knob[0][Knob::Strength] = 0.f;
        for (int i = 0; i < kRate / 5; ++i) r.step(0.f);
        bool exact = true;
        for (int i = 1; i <= kRate / 20; ++i) {
            const float v = rate * (float)i / (float)kRate;
            exact = exact && r.step(v) == v;
        }
        if (rate < 40.f) check(exact, "with Constant time on, a ramp at 30 V/s passes straight through");
        else check(!exact, "with Constant time on, a ramp at 50 V/s glides");
    }
}

// With Every note and Constant time both on, a glide plays every semitone over the slew's time whatever its distance:
// C4 to C5 and C4 to E4 each play every semitone, the last after 4,000 samples and by the 4,800th, at 100 ms.
void testEveryNoteWithConstantTime() {
    for (int to : {12, 4}) {
        Rig r;
        r.everyNote(true);
        r.constantTime(true);
        for (int i = 0; i < kRate / 5; ++i) r.step(0.f);
        std::vector<float> notes{0.f};
        int last = 0;
        for (int i = 1; i <= 6000; ++i) {
            const float y = r.step((float)to / 12.f);
            if (y != notes.back()) { notes.push_back(y); last = i; }
        }
        check(sameNotes(notes, semitoneRange(0, to)) && last > 4000 && last <= 4800,
              "with Constant time, C4 to " + std::to_string(to) + " semitones up plays every semitone over most of the slew's time, "
              "its last note at sample " + std::to_string(last));
    }
}

} // namespace

namespace pqtests {

// Returns 0 when every slew options test passes.
int run_slew_options_tests() {
    failures = 0;
    testEveryNotePassesEveryNote();
    testEveryNoteInAnUnequalTuning();
    testEveryNoteStaysBetweenItsScaleNotes();
    testLandingFollowsTheLatch();
    testDirectionalLanding();
    testCaughtUpPlaysAsOff();
    testSlowLfo();
    testStrumHoldsThenGlides();
    testEveryNoteTurnedOnMidGlide();
    testEveryNotePerDirection();
    testEveryNoteTurnsAround();
    testStrumHoldAfterBrokenGlide();
    testPreIgnoresEveryNote();
    testConstantTimeInBothChains();
    testConstantTimeStrumAndWidth();
    testConstantTimeRamps();
    testEveryNoteWithConstantTime();
    if (failures) std::fprintf(stderr, "Slew options tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
