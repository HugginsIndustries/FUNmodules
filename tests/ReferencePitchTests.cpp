// Tests of the reference pitch (Reference pitch in docs/design.md): the standards and their shifts from Rack's A4
// (src/core/ReferencePitch), every kind of tuning placed with its note nearest the reference note on it
// (placeOnReference in src/core/TuningTable), 12-EDO and every EDO of a multiple of 4 steps unmoved at A4 = 440 Hz, and
// the engine moving the note the quantizer plays by the shift before the strength blend (src/core/QuantaEngine).
#include "../src/core/OutputUnits.hpp"
#include "../src/core/QuantaEngine.hpp"
#include "../src/core/ReferencePitch.hpp"
#include "../src/core/TuningTable.hpp"
#include "TuningLookups.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <utility>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Reference pitch test failed: %s\n", what.c_str()); ++failures; }
}

using hi::dsp::ReferencePitch;
using hi::dsp::TableNote;
using hi::dsp::TuningTable;

ReferencePitch a4(double hz) {
    ReferencePitch r;
    r.note = 9;
    r.hz = hz;
    return r;
}

ReferencePitch scientific() {
    ReferencePitch r;
    r.note = 0;
    r.hz = 256.0;
    return r;
}

// The frequency note k of table t sounds at, its reference's shift included, by Rack's standard.
double hertzOfNote(TableNote k, const TuningTable& t) {
    return hi::ui::hertzOf((hi::dsp::noteCents(k, t) + t.shiftCents) / 1200.0);
}

// Entry `entry` of period 0.
TableNote entryNote(int entry) {
    TableNote k;
    k.entry = entry;
    return k;
}

bool near(double a, double b, double tolerance) { return std::fabs(a - b) <= tolerance; }

TuningTable edoTable(int n, const ReferencePitch& reference = ReferencePitch(), int root = 0,
                     const std::vector<uint8_t>& mask = std::vector<uint8_t>()) {
    return hi::dsp::tableForSettings(hi::dsp::kTuningEdo, n, 9, 0.f, {}, root, mask, reference);
}

TuningTable unequalAt(const hi::dsp::UnequalTuning& u, int root, const ReferencePitch& reference = ReferencePitch()) {
    return hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 9, 0.f, u, root, {}, reference);
}

} // namespace

// The 15 standards run low to high by the A4 each plays in 12-EDO, a new module's A4 = 440 Hz among them, each moving
// every note by its distance from Rack's A4, 1200 * log2 of its A4 over 440 Hz, worked out apart from the code to a
// hundredth of a cent, and A4 = 440 Hz by exactly 0.
void testStandards() {
    const std::vector<hi::music::ReferenceStandard>& standards = hi::music::referenceStandards();
    check(standards.size() == 15, "15 standards: " + std::to_string(standards.size()));
    const double shifts[] = {-199.98, -101.27, -70.26, -39.80, -37.63, -31.77, -19.79, -3.94, 0.0, 7.85, 11.76, 15.67, 48.50, 61.84, 99.39};
    bool ascending = true, measured = true, newModule = false;
    double lastA4 = 0.0;
    for (size_t i = 0; i < standards.size() && i < 15; ++i) {
        const double shift = hi::dsp::referenceShiftCents(standards[i].pitch);
        const double a4Hz = hi::dsp::kRackA4Hz * std::pow(2.0, shift / 1200.0);
        ascending = ascending && a4Hz > lastA4;
        lastA4 = a4Hz;
        measured = measured && near(shift, shifts[i], 0.005);
        newModule = newModule || standards[i].pitch == ReferencePitch();
    }
    check(ascending, "the standards run low to high by their A4");
    check(measured, "each standard's shift is its A4's distance from 440 Hz");
    check(newModule, "a new module's reference, A4 = 440 Hz, is a standard");
    check(hi::dsp::referenceShiftCents(ReferencePitch()) == 0.0, "A4 = 440 Hz moves no note");
    check(hi::dsp::referenceNoteCents(ReferencePitch()) == 900.0 && hi::dsp::referenceNoteCents(scientific()) == 0.0,
          "A4 is 900 cents above middle C by Rack's standard, and C4 is on it");
}

// At A4 = 440 Hz every EDO whose step count is a multiple of 4 has a step on A4, so its table, with any root and scale,
// is bit for bit the table its step 0 on 0 V builds, with no shift: 12-EDO's and 120-EDO's patches, presets and goldens
// play as they did. Another EDO's step 0 moves, by less than half a step.
void testFourDividesUnmoved() {
    std::mt19937 rng(7);
    bool same = true, unmoved = true;
    for (int n = 4; n <= 120; n += 4)
        for (int trial = 0; trial < 4; ++trial) {
            std::vector<uint8_t> mask((size_t)n, 0);
            for (auto& bit : mask) bit = (uint8_t)(rng() % 2);
            mask[0] = 1;
            const int root = (int)(rng() % (unsigned)n);
            const TuningTable placed = edoTable(n, ReferencePitch(), root, mask);
            const TuningTable plain = hi::dsp::makeEqualTable(n, 1200.0, mask.data(), n, root);
            unmoved = unmoved && placed.originCents == 0.0 && placed.shiftVolts == 0.f && placed.shiftCents == 0.0;
            same = same && placed.offsets == plain.offsets && placed.midUp == plain.midUp && placed.midDn == plain.midDn &&
                   placed.allowed == plain.allowed;
            for (int k = -40; k <= 40 && same; ++k) {
                const TableNote note = hi::dsp::noteOfNumber(k, placed);
                same = hi::dsp::noteVolts(note, placed) == hi::dsp::noteVolts(note, plain);
            }
        }
    check(unmoved, "every EDO of a multiple of 4 steps keeps its origin 0 and no shift at A4 = 440 Hz");
    check(same, "and plays every note and midpoint bit for bit as with its step 0 on 0 V");
    bool halfStep = true;
    for (int n = 1; n <= 120; ++n)
        if (n % 4 != 0) {
            const TuningTable t = edoTable(n);
            halfStep = halfStep && t.originCents != 0.0 && std::fabs(t.originCents) <= 600.0 / n + 1e-9;
        }
    check(halfStep, "every other EDO's step 0 moves, within half a step of 0 V");
}

// Each kind of tuning lands its note nearest the reference note on the reference pitch: EDOs, the step nearest A4, the
// upper one on a tie, as 10-EDO's half-step move shows; a non-octave tuning, Bohlen-Pierce, its step nearest A4 itself;
// and an unequal tuning, from its root's 12-EDO pitch, its note nearest A4, so Pythagorean on F# plays F# at 371.25 Hz
// and A at 440.00 Hz, and 5-limit just on C plays C at 264.00 Hz. At C4 = 256 Hz, 12-EDO's and 53-EDO's C play 256.00
// Hz, and Pythagorean on C plays its A, 27/16 above C, at 432.00 Hz.
void testPlacements() {
    // The note on the reference note sits on it by Rack's standard, to a billionth of a cent, and sounds at the reference
    // pitch, to the hundredth of a Hz a readout shows, as kFreqC4 is rounded to a ten-thousandth of a Hz
    auto onReference = [](const TuningTable& t, double hz) {
        const double target = hz == 256.0 ? 0.0 : 900.0;
        return near(hi::dsp::noteCents(t.onReference, t), target, 1e-9) && near(hertzOfNote(t.onReference, t), hz, 0.005);
    };

    const TuningTable thirteen = edoTable(13);
    check(near(thirteen.originCents, -23.08, 0.005) && thirteen.onReference.entry == 10 && onReference(thirteen, 440.0),
          "13-EDO moves -23.08 cents, its step 10 on A4 = 440 Hz");
    const TuningTable ten = edoTable(10);
    check(near(ten.originCents, -60.0, 1e-9) && ten.onReference.entry == 8 && onReference(ten, 440.0),
          "10-EDO, with A4 halfway between steps 7 and 8, puts the upper one on it, moving -60 cents");

    const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
    const TuningTable bohlen = hi::dsp::tableForSettings(hi::dsp::kTuningNonOctave, 12, bp.steps, bp.periodOct, {}, 0, {});
    check(near(bohlen.originCents, 22.17, 0.005) && bohlen.onReference.entry == 6 && onReference(bohlen, 440.0),
          "Bohlen-Pierce moves +22.17 cents, its step 6 on A4 = 440 Hz");

    const TuningTable pythagoreanFs = unequalAt(pqtests::builtIn("Pythagorean"), 6);
    check(near(hertzOfNote(entryNote(0), pythagoreanFs), 371.25, 0.005) && onReference(pythagoreanFs, 440.0) &&
              pythagoreanFs.onReference.entry == 3,
          "Pythagorean on F# plays F# at 371.25 Hz and its 32/27 above F#, A, at 440.00 Hz");
    const TuningTable justC = unequalAt(pqtests::builtIn("5-limit just"), 0);
    check(near(hertzOfNote(entryNote(0), justC), 264.0, 0.005) && onReference(justC, 440.0),
          "5-limit just on C plays C at 264.00 Hz and its 5/3, A, at 440.00 Hz");

    const TuningTable twelveSci = edoTable(12, scientific());
    const TuningTable fiftyThreeSci = edoTable(53, scientific());
    check(twelveSci.originCents == 0.0 && onReference(twelveSci, 256.0) && twelveSci.onReference.entry == 0 &&
              fiftyThreeSci.originCents == 0.0 && onReference(fiftyThreeSci, 256.0),
          "at C4 = 256 Hz, 12-EDO's and 53-EDO's step 0, C, plays 256.00 Hz");
    const TuningTable pythagoreanC = unequalAt(pqtests::builtIn("Pythagorean"), 0, scientific());
    check(onReference(pythagoreanC, 256.0) && near(hertzOfNote(entryNote(9), pythagoreanC), 432.0, 0.005),
          "at C4 = 256 Hz, Pythagorean on C plays C at 256.00 Hz and A at 432.00 Hz");
}

// An imported tuning with two notes equally far from A4, a whole-tone scale on C, whose G# and A# are each 100 cents from
// it, puts the upper one, A#, on it, as it does when the lower one is nearer by less than a tie's width, 1e-10 cents,
// which a float's rounding could give; a note nearer by more than that is the one placed.
void testUpperNoteOnATie() {
    hi::dsp::UnequalTuning wholeTone;
    wholeTone.offsets = {0.0, 200.0, 400.0, 600.0, 800.0, 1000.0};
    wholeTone.name = "Whole tone";
    const TuningTable t = unequalAt(wholeTone, 0);
    check(t.onReference.entry == 5 && t.originCents == -100.0, "the upper of two equally near notes, A#, moves onto A4");
    hi::dsp::UnequalTuning hair = wholeTone;
    hair.offsets[4] = 800.0 + 1e-10;
    check(unequalAt(hair, 0).onReference.entry == 5, "a lower note nearer by 1e-10 cents still ties, and the upper one wins");
    hi::dsp::UnequalTuning nearer = wholeTone;
    nearer.offsets[4] = 800.0 + 1e-6;
    check(unequalAt(nearer, 0).onReference.entry == 4, "a lower note nearer by 1e-6 cents is the one placed");
}

namespace {

float noRandom() { return 0.f; }

// An engine on a table, Nearest, every channel's knobs as a new module's but their strength, on one channel.
struct Rig {
    hi::dsp::QuantaSettings s;
    hi::dsp::QuantizerTables tables;
    hi::dsp::QuantaEngine engine{noRandom, 8};
    hi::dsp::QuantaEngine::Inputs in;
    hi::dsp::QuantaEngine::Outputs out;

    explicit Rig(const TuningTable& t) : tables(hi::dsp::quantizerTables(t)) {
        s.quantizer.roundMode = 1;
        in.autoWidth = 1;
    }
    float play(float volts, int samples = 4) {
        in.in[0] = volts;
        for (int i = 0; i < samples; ++i) engine.process(s, tables, in, out);
        return engine.lastOut(0);
    }
};

} // namespace

// At A4 = 415 Hz in 12-EDO, a 0.75 V input, Rack's A4, plays 415's A4, 415.00 Hz, at 100% strength, in either position
// of the quantizer and on a glide with Every note on, and plays its input exactly at 0%, since the shift joins the note
// before the strength blend (Raw voices at 0%). At 50% it plays halfway between its input and the moved note.
void testShiftBeforeTheBlend() {
    const TuningTable t = edoTable(12, a4(415.0));
    for (int pos = 0; pos < 2; ++pos) {
        const std::string where = pos == 0 ? "Quantize → Slew" : "Slew → Quantize";
        Rig r(t);
        r.s.quantizer.position = pos == 0 ? hi::dsp::QuantizerSettings::Pre : hi::dsp::QuantizerSettings::Post;
        r.in.knob[0][hi::dsp::ChannelKnob::Strength] = 1.f;
        const float full = r.play(0.75f);
        check(near(hi::ui::hertzOf(full), 415.0, 0.005), where + ": 0.75 V at 100% plays 415.00 Hz: " + std::to_string(hi::ui::hertzOf(full)));
        check(full == 0.75f + t.shiftVolts, where + ": the note plus the shift, in float");
        r.in.knob[0][hi::dsp::ChannelKnob::Strength] = 0.f;
        check(r.play(0.75f) == 0.75f, where + ": at 0% the input plays exactly");
        r.in.knob[0][hi::dsp::ChannelKnob::Strength] = 0.5f;
        check(near(r.play(0.74f), 0.74f + 0.5f * (0.75f + t.shiftVolts - 0.74f), 1e-6), where + ": at 50% halfway between the input and the moved note");
    }
    // A glide with Every note on, an octave a second, plays each of the tuning's notes moved, on its way to the moved note
    Rig r(t);
    r.s.quantizer.position = hi::dsp::QuantizerSettings::Post;
    r.in.knob[0][hi::dsp::ChannelKnob::Strength] = 1.f;
    r.in.knob[0][hi::dsp::ChannelKnob::RiseTime] = hi::dsp::glide::secToKnob(1.f);
    r.s.channels[0].everyNote[hi::dsp::kRise] = true;
    r.s.channels[0].constantTime[hi::dsp::kRise] = false;
    r.play(0.f);
    bool onMovedNotes = true;
    for (int i = 0; i < 48000; ++i) {
        const float out = r.play(0.75f, 1) - t.shiftVolts;
        onMovedNotes = onMovedNotes && near(out * 12.f, std::round(out * 12.f), 1e-4);
    }
    check(onMovedNotes, "a glide with Every note on plays each 12-EDO note moved by the shift");
    check(near(hi::ui::hertzOf(r.play(0.75f)), 415.0, 0.005), "and lands on 415's A4");
}

// A reference pick publishes a new table, so a playing channel's latch starts again, and its note, moved by another
// shift, fires its change gate, as a tuning change that moves its note does; the same reference published again plays
// the same note and fires none.
void testGateOnAReferencePick() {
    Rig r(edoTable(12));
    r.in.knob[0][hi::dsp::ChannelKnob::Strength] = 1.f;
    r.play(0.25f, 8);
    r.tables = hi::dsp::quantizerTables(edoTable(12));
    r.in.in[0] = 0.25f;
    r.engine.process(r.s, r.tables, r.in, r.out);
    check(!r.out.noteChanged[0], "the same reference published again fires no gate");
    r.tables = hi::dsp::quantizerTables(edoTable(12, a4(415.0)));
    r.engine.process(r.s, r.tables, r.in, r.out);
    check(r.out.noteChanged[0], "a reference pick fires a playing channel's gate");
    r.engine.process(r.s, r.tables, r.in, r.out);
    check(!r.out.noteChanged[0], "once");
}

// A vibrato with Depth in steps swings a step of the scale either side of the note the channel plays, so in C major on
// E, a semitone up to F and a tone down to D, at every reference: the note it reads is the table's, without the shift,
// which at 415 Hz would otherwise read as the D# below.
void testStepDepthAtAReference() {
    const std::vector<uint8_t> major = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    auto swing = [&](const ReferencePitch& reference) {
        Rig r(edoTable(12, reference, 0, major));
        r.in.knob[0][hi::dsp::ChannelKnob::Strength] = 1.f;
        r.in.knob[0][hi::dsp::ChannelKnob::Rate] = 0.5f;
        r.in.knob[0][hi::dsp::ChannelKnob::Depth] = hi::dsp::depthStepsTurn(1.f);
        r.s.channels[0].depthInSteps = true;
        r.s.channels[0].stepsInScale = true;
        const float note = 4.f / 12.f + r.tables.scale.shiftVolts;
        float lo = 0.f, hi = 0.f;
        for (int i = 0; i < 48000; ++i) {
            const float v = r.play(4.f / 12.f, 1) - note;
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        return std::make_pair(lo * 1200.f, hi * 1200.f);
    };
    const std::pair<float, float> at440 = swing(ReferencePitch()), at415 = swing(a4(415.0));
    check(near(at440.second, 100.0, 0.5) && near(at440.first, -200.0, 0.5),
          "at A4 = 440 Hz E swings to F above and D below: " + std::to_string(at440.first) + " to " + std::to_string(at440.second));
    check(near(at415.first, at440.first, 0.01) && near(at415.second, at440.second, 0.01),
          "at A4 = 415 Hz E swings the same: " + std::to_string(at415.first) + " to " + std::to_string(at415.second));
}

// Halfway inputs (Halfway inputs in docs/design.md) in a placed tuning: in 13-EDO, moved -23.08 cents, with steps 0 and 2
// of each period in the scale but not 1, an input on step 1, a tuned input exactly halfway, plays step 2, the upper note,
// in every period, those below 0 V included, as it does unplaced.
void testHalfwayInPlacedTuning() {
    const std::vector<uint8_t> mask = {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    const TuningTable t = edoTable(13, ReferencePitch(), 0, mask);
    bool upper = true;
    for (int period = -3; period <= 3; ++period) {
        TableNote on;
        on.entry = 1;
        on.period = period;
        TableNote want = on;
        want.entry = 2;
        upper = upper && hi::dsp::nearestAllowedNote(hi::dsp::noteVolts(on, t), t) == want;
    }
    check(t.originCents != 0.0 && upper, "an input on placed 13-EDO's step 1, halfway, plays step 2 in every period, below 0 V too");
}

namespace pqtests {
int run_reference_pitch_tests() {
    failures = 0;
    testStandards();
    testFourDividesUnmoved();
    testPlacements();
    testUpperNoteOnATie();
    testShiftBeforeTheBlend();
    testGateOnAReferencePick();
    testStepDepthAtAReference();
    testHalfwayInPlacedTuning();
    if (failures == 0) std::printf("Reference pitch tests passed.\n");
    else std::printf("Reference pitch tests FAILED: %d check(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
} // namespace pqtests
