// Unit tests for the tuning tables (src/core/TuningTable) and their publication to process()
// (src/core/TablePublisher): the generator's invariants for every EDO and non-octave preset, the invariant
// check, the scale arrays and midpoints, the nearest allowed note in cents, the bound on Pre's nudges, the
// offsets' move through the notes, and the publisher's hand-off.
#include "../src/core/TuningTable.hpp"
#include "../src/core/ScalaParser.hpp"
#include "../src/core/TablePublisher.hpp"
#include "../src/core/TuningPresets.hpp"
#include "TuningLookups.hpp"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Tuning table test failed: %s\n", what.c_str()); ++failures; }
}

using hi::dsp::TuningTable;

std::vector<uint8_t> degMask(int n, std::initializer_list<int> degs) {
    std::vector<uint8_t> m((size_t)n, 0);
    for (int d : degs) m[(size_t)d] = 1;
    return m;
}

TuningTable edo(int n, const std::vector<uint8_t>& mask, int root = 0) {
    return hi::dsp::makeEqualTable(n, 1200.0, mask.data(), (int)mask.size(), root);
}

const std::vector<uint8_t> kMajor = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};

// Every EDO from 1 to 120 and every non-octave preset gives a table that holds the invariants, with its notes
// at equal steps and the preset's period exactly as the quantizer computes it.
void testGeneratedTablesHoldInvariants() {
    for (int n = 1; n <= 120; ++n) {
        const TuningTable t = hi::dsp::tableForSettings(0, n, 9, 0.f, {}, 0, std::vector<uint8_t>((size_t)n, 1));
        const char* broken = hi::dsp::checkTable(t);
        check(broken == nullptr, std::to_string(n) + "-EDO holds the invariants" + (broken ? std::string(": ") + broken : ""));
        check(t.size() == n && t.periodCents == 1200.0 && t.periodOct == 1.f, std::to_string(n) + "-EDO has n notes per 1200 cents");
        bool equal = true;
        for (int i = 0; i < n; ++i) equal = equal && std::fabs(t.offsets[(size_t)i] - 1200.0 * i / n) < 1e-9;
        check(equal, std::to_string(n) + "-EDO's notes are equal steps");
    }
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets()) {
        const TuningTable t = hi::dsp::tableForSettings(1, 12, p.steps, p.periodOct, {}, 0, std::vector<uint8_t>((size_t)p.steps, 1));
        const char* broken = hi::dsp::checkTable(t);
        check(broken == nullptr, std::string(p.name) + " holds the invariants" + (broken ? std::string(": ") + broken : ""));
        check(t.size() == p.steps && t.periodOct == p.periodOct, std::string(p.name) + " has its steps and exact period");
    }
}

// checkTable names each broken invariant.
void testCheckTableRejectsMalformed() {
    const TuningTable good = edo(12, kMajor);
    check(hi::dsp::checkTable(good) == nullptr, "12-EDO major is valid");
    struct Case { const char* what; void (*breakIt)(TuningTable&); };
    const Case cases[] = {
        {"a period of 0", [](TuningTable& t) { t.periodCents = 0.0; }},
        {"a period too large for a float", [](TuningTable& t) { t.periodCents = 1e42; t.periodOct = std::numeric_limits<float>::infinity(); }},
        {"no notes", [](TuningTable& t) { t.offsets.clear(); }},
        {"a first note above 0", [](TuningTable& t) { t.offsets[0] = 5.0; }},
        {"descending notes", [](TuningTable& t) { std::swap(t.offsets[3], t.offsets[4]); }},
        {"a last note at the period", [](TuningTable& t) { t.offsets.back() = 1200.0; }},
        {"two notes within 0.01 cents", [](TuningTable& t) { t.offsets[5] = t.offsets[4] + 0.005; }},
        {"a last note within 0.01 cents of the period", [](TuningTable& t) { t.offsets.back() = 1199.995; }},
        {"a scale of the wrong size", [](TuningTable& t) { t.allowed.pop_back(); }},
        {"a scale with no notes", [](TuningTable& t) { t.allowed.assign(t.allowed.size(), 0); }},
    };
    for (const Case& c : cases) {
        TuningTable t = good;
        c.breakIt(t);
        check(hi::dsp::checkTable(t) != nullptr, std::string("checkTable rejects ") + c.what);
    }
}

// The scale arrays: the root rotates the root-relative mask onto the notes, nextUp and nextDn count to
// the next allowed note either way, and a mask of the wrong length or an empty mask allows every note,
// since a scale always keeps a note.
void testScale() {
    const TuningTable d = edo(12, kMajor, 2);          // D major: D E F# G A B C#
    std::vector<int> on;
    for (int i = 0; i < 12; ++i) if (d.allowed[(size_t)i]) on.push_back(i);
    check(on == std::vector<int>({1, 2, 4, 6, 7, 9, 11}), "D major allows C# D E F# G A B");
    check(d.nextUp[2] == 2 && d.nextDn[2] == 1, "from D the next notes are E up and C# down");
    check(d.nextUp[0] == 1 && d.nextDn[0] == 1, "from C, off the scale, the next notes are C# up and B down");
    check(d.nextUp[11] == 2 && d.nextDn[1] == 2, "nextUp and nextDn wrap across the octave");
    const TuningTable rootPast = edo(12, kMajor, 14);
    check(rootPast.allowed == d.allowed, "a root past the step count wraps");

    const TuningTable single = edo(12, degMask(12, {5}));
    check(single.nextUp[5] == 12 && single.nextDn[5] == 12, "a single note's next note is itself a period away");

    const TuningTable wrongLength = hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 7, 0);
    bool allOn = true;
    for (int i = 0; i < 12; ++i) allOn = allOn && wrongLength.allowed[(size_t)i] && wrongLength.nextUp[(size_t)i] == 1;
    check(allOn, "a mask of the wrong length allows every note");

    // At every root of several step counts, allowed is the mask rotated by the root, and nextUp and nextDn
    // count to the next allowed note as a scan does.
    std::mt19937 rng(7);
    for (int n : {1, 5, 12, 31, 120}) {
        for (int m = 0; m < 3; ++m) {
            std::vector<uint8_t> mask((size_t)n, 0);
            for (auto& bit : mask) bit = (rng() % 3 == 0) ? 1 : 0;
            mask[rng() % (unsigned)n] = 1;
            for (int root = 0; root < n; ++root) {
                const TuningTable t = edo(n, mask, root);
                bool ok = true;
                for (int i = 0; i < n; ++i) {
                    ok = ok && t.allowed[(size_t)i] == mask[(size_t)(((i - root) % n + n) % n)];
                    int up = 1, dn = 1;
                    while (!mask[(size_t)(((i + up - root) % n + n) % n)]) ++up;
                    while (!mask[(size_t)(((i - dn - root) % n + n) % n)]) ++dn;
                    ok = ok && t.nextUp[(size_t)i] == up && t.nextDn[(size_t)i] == dn;
                }
                check(ok, std::to_string(n) + "-EDO at root " + std::to_string(root) + ": the scale arrays are the mask rotated by the root");
            }
        }
    }

    for (int n : {1, 12, 31}) {
        const TuningTable empty = edo(n, std::vector<uint8_t>((size_t)n, 0), 5 % n);
        const TuningTable full = edo(n, std::vector<uint8_t>((size_t)n, 1), 5 % n);
        check(empty.allowed == full.allowed && empty.nextUp == full.nextUp && empty.nextDn == full.nextDn,
              std::to_string(n) + "-EDO: an empty mask allows every note, as a full one does");
        const TuningTable emptySettings = hi::dsp::tableForSettings(0, n, 9, 0.f, {}, 0, std::vector<uint8_t>((size_t)n, 0));
        check(emptySettings.allowed == full.allowed, std::to_string(n) + "-EDO: the settings' empty mask allows every note");
    }
    check(hi::dsp::playsEveryNote(nullptr, 0, 12) && hi::dsp::playsEveryNote(kMajor.data(), 7, 12) &&
          hi::dsp::playsEveryNote(std::vector<uint8_t>(12, 0).data(), 12, 12) && !hi::dsp::playsEveryNote(kMajor.data(), 12, 12),
          "a missing, wrong-length or empty mask plays every note, and a scale plays its own");
}

// tableForSettings keeps the quantizer's fallbacks.
void testSettingsFallbacks() {
    const std::vector<uint8_t> none;
    const TuningTable unsetEdo = hi::dsp::tableForSettings(0, 0, 9, 0.f, {}, 0, none);
    check(unsetEdo.size() == 12 && unsetEdo.periodCents == 1200.0, "an unset EDO is 12-EDO");
    const TuningTable nonOctave = hi::dsp::tableForSettings(1, 12, 13, std::log2(3.f), {}, 0, none);
    check(nonOctave.size() == 13 && nonOctave.periodOct == std::log2(3.f) && nonOctave.periodCents == 1200.0 * (double)std::log2(3.f),
          "a non-octave tuning keeps its steps and its exact period");
}

float volts(double cents) { return (float)(cents / 1200.0); }

// The midpoints: midUp[i] and midDn[i] lie halfway to the next allowed note either way, in cents from the
// start of note i's period, across the period boundary too.
void testMidpoints() {
    const TuningTable d = edo(12, kMajor, 2);          // D major: C# D E F# G A B
    check(d.midUp[2] == 300.0 && d.midDn[2] == 150.0, "from D, the midpoints to E and C#");
    check(d.midUp[11] == 1200.0 && d.midDn[1] == 0.0, "from B and C#, the midpoints across the octave");
    check(d.midUp[0] == 50.0 && d.midDn[0] == -50.0, "from C, off the scale, the midpoints to C# and B");
    const TuningTable single = edo(12, degMask(12, {5}));
    check(single.midUp[5] == 500.0 + 600.0 && single.midDn[5] == 500.0 - 600.0, "a single note's midpoints are half a period away");
    TuningTable broken = d;
    broken.midUp.pop_back();
    check(hi::dsp::checkTable(broken) != nullptr, "checkTable rejects midpoints of the wrong size");
}

// nearestAllowedNote: the nearest allowed note in cents, across period boundaries both ways, and at a
// midpoint the upper note, except below 0 V between notes an odd number of notes apart.
void testNearestAllowedNote() {
    auto nearestAllowedNote = [](float v, const TuningTable& t) { return hi::dsp::noteNumber(hi::dsp::nearestAllowedNote(v, t), t); };
    const TuningTable chromatic = edo(12, std::vector<uint8_t>(12, 1));
    check(nearestAllowedNote(0.37f, chromatic) == 4, "chromatic: 444 cents plays E");

    const TuningTable cMajor = edo(12, kMajor);
    check(nearestAllowedNote(volts(1160.0), cMajor) == 12, "C major: B+60 cents plays the next period's C, not B");
    check(nearestAllowedNote(volts(-40.0), cMajor) == 0 && nearestAllowedNote(volts(-60.0), cMajor) == -1,
          "C major: just below C plays C, and below the midpoint B");

    const TuningTable dMajor = edo(12, kMajor, 2);      // C is off
    check(nearestAllowedNote(volts(30.0), dMajor) == 1, "D major: just above C, off the scale, plays C#");
    const TuningTable eMinorTriad = edo(12, degMask(12, {4, 7, 11}));
    check(nearestAllowedNote(volts(20.0), eMinorTriad) == -1, "E G B: just above C, off the scale, plays the previous period's B");

    // Midpoints, as the step quantizer's rounding of half steps away from 0 chose them.
    check(nearestAllowedNote((float)2.5 / 12.f, chromatic) == 3 && nearestAllowedNote(-(float)2.5 / 12.f, chromatic) == -3,
          "chromatic half steps go away from 0");
    const TuningTable wholeTone = edo(12, degMask(12, {0, 2, 4, 6, 8, 10}));
    check(nearestAllowedNote(1.f / 12.f, wholeTone) == 2 && nearestAllowedNote(-1.f / 12.f, wholeTone) == 0,
          "an even gap's midpoint goes up on both sides of 0");
    const TuningTable thirds = edo(12, degMask(12, {0, 3, 6, 9}));
    check(nearestAllowedNote(0.125f, thirds) == 3 && nearestAllowedNote(-0.125f, thirds) == -3,
          "an odd gap's midpoint goes up above 0 and down below it");
    const TuningTable noRoot7 = edo(7, degMask(7, {1, 2, 3, 4, 5, 6}));
    check(nearestAllowedNote(0.f, noRoot7) == 1, "a midpoint across a period boundary goes up");

    // The float nearest a midpoint is on it, wherever its rounding falls: float(10/12) is below the A-B
    // midpoint of C major and float(22/12) above it, and both play B; one float step further down is A.
    const float aSharp = 10.f / 12.f, aSharpUp = 22.f / 12.f;
    check((double)aSharp * 1200.0 < 1000.0 && (double)aSharpUp * 1200.0 > 2200.0, "float(10/12) is below the A-B midpoint and float(22/12) above");
    check(nearestAllowedNote(aSharp, cMajor) == 11 && nearestAllowedNote(aSharpUp, cMajor) == 23, "A# plays B in both octaves");
    check(nearestAllowedNote(std::nextafter(aSharp, 0.f), cMajor) == 9, "one float step below A# plays A");
}

// boundNote keeps a note within the range window as Pre's nudges do: the highest allowed note within it, or
// the highest note within it when none is allowed there; below mirrors it. noteBounds finds the window's
// notes around 0 V, or around a center the Range offset moves it to.
void testBoundNote() {
    auto boundNote = [](int note, const hi::dsp::NoteBounds& b, const TuningTable& t) {
        return hi::dsp::noteNumber(hi::dsp::boundNote(hi::dsp::noteOfNumber(note, t), b, t), t);
    };
    const TuningTable cMajor = edo(12, kMajor);
    const hi::dsp::NoteBounds half = hi::dsp::noteBounds(0.f, 0.5f, cMajor);
    check(hi::dsp::noteNumber(half.top, cMajor) == 6 && hi::dsp::noteNumber(half.bottom, cMajor) == -6, "0.5 V spans F#4 down to F#3");
    check(boundNote(7, half, cMajor) == 5, "bound 0.5 V: G above F# becomes F, the highest allowed note within it");
    check(boundNote(-7, half, cMajor) == -5, "bound 0.5 V: F below -F# becomes G, the lowest allowed note within it");
    check(boundNote(5, half, cMajor) == 5 && boundNote(6, half, cMajor) == 6, "a note within the bound stays");
    const hi::dsp::NoteBounds moved = hi::dsp::noteBounds(1.f, 0.5f, cMajor);
    check(hi::dsp::noteNumber(moved.top, cMajor) == 18 && hi::dsp::noteNumber(moved.bottom, cMajor) == 6,
          "a window of 0.5 V around 1 V spans F#5 down to F#4");
    check(boundNote(19, moved, cMajor) == 17 && boundNote(5, moved, cMajor) == 7,
          "bound 0.5 V around 1 V: G5 becomes F5 and F4 becomes G4, the allowed notes within it");
    const TuningTable onlyFs = edo(12, degMask(12, {6}));
    const hi::dsp::NoteBounds quarter = hi::dsp::noteBounds(0.f, 0.25f, onlyFs);
    check(boundNote(6, quarter, onlyFs) == 3, "bound with no allowed note within it: the highest note within it");
    check(boundNote(-6, quarter, onlyFs) == -3, "bound with no allowed note within it, below: the lowest note within it");
}

// A 5-limit just major tuning, an unequal tuning.
hi::dsp::UnequalTuning justMajor() {
    hi::dsp::UnequalTuning j;
    for (double ratio : {1.0, 9.0 / 8.0, 5.0 / 4.0, 4.0 / 3.0, 3.0 / 2.0, 5.0 / 3.0, 15.0 / 8.0})
        j.offsets.push_back(1200.0 * std::log2(ratio));
    j.periodCents = 1200.0;
    j.name = "Just major";
    return j;
}

// Root moves an unequal tuning (Root moves unequal tunings): with Root D a just major table's first note
// plays 200 cents above middle C, 0 V, and every note keeps its ratio to it, in every period; the scale
// counts from the first note, and the lookups count from the origin. EDO and non-octave tables keep origin 0.
void testUnequalTableOrigin() {
    const hi::dsp::UnequalTuning just = justMajor();
    const std::vector<uint8_t> none;
    const TuningTable d = hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 9, 0.f, just, 2, none);
    check(hi::dsp::checkTable(d) == nullptr, "just major on D holds the invariants");
    check(d.originCents == 200.0 && d.name == "Just major", "Root D puts the first note 200 cents above middle C");
    bool ratios = true, nearest = true;
    for (int period = -3; period <= 3; ++period)
        for (int e = 0; e < d.size(); ++e) {
            hi::dsp::TableNote k;
            k.entry = e; k.period = period;
            ratios = ratios && hi::dsp::noteCents(k, d) == 200.0 + 1200.0 * period + just.offsets[(size_t)e];
            nearest = nearest && hi::dsp::nearestAllowedNote(hi::dsp::noteVolts(k, d), d) == k;
        }
    check(ratios, "every note is 200 cents plus its ratio above middle C, in every period");
    check(nearest, "an input on each note plays that note");
    auto nearestAt = [&](double cents) { return hi::dsp::noteNumber(hi::dsp::nearestAllowedNote(volts(cents), d), d); };
    check(nearestAt(0.0) == -1, "middle C, nearer the C# at 88 cents than the B at -94, plays that C#");
    check(nearestAt(150.0) == 0 && nearestAt(140.0) == -1, "the C#-D midpoint, at 144 cents, counts from the origin");

    const TuningTable c = hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 9, 0.f, just, 14, none);
    check(c.originCents == 200.0, "a root above 11 wraps to its note name");
    const TuningTable scale = hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 9, 0.f, just, 2, degMask(7, {0, 2, 4}));
    check(scale.allowed == std::vector<uint8_t>({1, 0, 1, 0, 1, 0, 0}), "the scale counts from the first note, whatever the root");

    // The range limit's notes count from the origin: the highest note within 1 V and the lowest within -1 V
    const hi::dsp::NoteBounds b = hi::dsp::noteBounds(0.f, 1.f, d);
    const double top = hi::dsp::noteCents(b.top, d), bottom = hi::dsp::noteCents(b.bottom, d);
    hi::dsp::TableNote above = b.top, below = b.bottom;
    above.entry = (above.entry + 1) % d.size(); if (above.entry == 0) ++above.period;
    below.entry = (below.entry + d.size() - 1) % d.size(); if (below.entry == d.size() - 1) --below.period;
    check(top <= 1200.0 && hi::dsp::noteCents(above, d) > 1200.0, "the bound's top is the highest note within 1 V");
    check(bottom >= -1200.0 && hi::dsp::noteCents(below, d) < -1200.0, "the bound's bottom is the lowest note within -1 V");

    check(edo(12, kMajor, 5).originCents == 0.0 && hi::dsp::tableForSettings(1, 12, 13, std::log2(3.f), just, 5, none).originCents == 0.0,
          "EDO and non-octave tables keep origin 0, whatever the root");
}

// The offsets move the input through the tuning's notes (Offsets in steps): in an unequal tuning, an octave one or
// Odd harmonics, whose period is a tritave, with Root moving it too, an input on each note of three periods moved +1,
// +4 and -3 steps lands on the note that many away, which the quantizer then plays, and one a quarter of the way to
// the next note lands a quarter of the way between the two it moves to. The EDO and non-octave tables are flagged
// equal, and the move adds exactly the steps' volts there; unequal tables, a Scala file of even steps included, aren't
// flagged. 0 steps returns the input in every tuning.
void testMoveBySteps() {
    using hi::dsp::noteOfNumber;
    using hi::dsp::noteCents;
    const std::vector<uint8_t> every;
    const double kCentsTolerance = 1e-3;       // a float input's rounding near 2 V is about 3e-4 cents
    for (const char* name : {"Otonal 8–16", "5-limit just", "Odd harmonics"}) {
        for (int root : {0, 2}) {
            const TuningTable t = hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 9, 0.f, pqtests::builtIn(name), root, every);
            const std::string where = std::string(name) + " on root " + std::to_string(root) + ": ";
            check(!t.equal, where + "the table isn't flagged equal");
            bool onNote = true, played = true, between = true, unmoved = true;
            for (int number = -t.size(); number < 2 * t.size(); ++number) {
                const double from = noteCents(noteOfNumber(number, t), t), next = noteCents(noteOfNumber(number + 1, t), t);
                const float quarter = volts(from + 0.25 * (next - from));
                for (int steps : {1, 4, -3}) {
                    const hi::dsp::TableNote to = noteOfNumber(number + steps, t);
                    const double toCents = noteCents(to, t), toNext = noteCents(noteOfNumber(number + steps + 1, t), t);
                    const float moved = hi::dsp::moveBySteps(volts(from), steps, t);
                    onNote = onNote && std::fabs(moved * 1200.0 - toCents) < kCentsTolerance;
                    played = played && hi::dsp::nearestAllowedNote(moved, t) == to;
                    const float movedQuarter = hi::dsp::moveBySteps(quarter, steps, t);
                    between = between && std::fabs(movedQuarter * 1200.0 - (toCents + 0.25 * (toNext - toCents))) < kCentsTolerance;
                }
                unmoved = unmoved && hi::dsp::moveBySteps(quarter, 0, t) == quarter;
            }
            check(onNote, where + "+1, +4 and -3 steps from every note land on the note that many away");
            check(played, where + "the quantizer plays the note the steps count to");
            check(between, where + "an input between two notes keeps its fraction between the two it moves to");
            check(unmoved, where + "0 steps returns the input");
        }
    }
    const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
    const TuningTable equals[] = {edo(12, kMajor), hi::dsp::tableForSettings(hi::dsp::kTuningEdo, 19, 9, 0.f, {}, 0, every),
                                  hi::dsp::tableForSettings(hi::dsp::kTuningNonOctave, 12, bp.steps, bp.periodOct, {}, 0, every)};
    for (const TuningTable& t : equals) {
        check(t.equal, t.name + ": the table is flagged equal");
        bool adds = true, unmoved = true;
        for (int i = -40; i <= 40; ++i) {
            const float in = 0.0371f * (float)i;
            for (int steps : {1, 4, -3, 13}) adds = adds && hi::dsp::moveBySteps(in, steps, t) == in + (float)steps / hi::dsp::stepsPerOctave(t);
            unmoved = unmoved && hi::dsp::moveBySteps(in, 0, t) == in;
        }
        check(adds, t.name + ": the move adds exactly the steps' volts");
        check(unmoved, t.name + ": 0 steps returns the input");
    }
    const hi::dsp::ScalaParse even = hi::dsp::parseScala("Twelve even steps\n12\n100.0\n200.0\n300.0\n400.0\n500.0\n600.0\n700.0\n"
                                                         "800.0\n900.0\n1000.0\n1100.0\n2/1\n");
    check(even.ok() && even.table.size() == 12 && !even.table.equal, "a Scala file of even steps isn't flagged equal");
}

// The publisher hands process() the newest table and frees the older ones once process() moved past them.
void testPublisher() {
    hi::dsp::TablePublisher pub(edo(12, kMajor));
    check(pub.acquire().scale.size() == 12, "acquire returns the first table");
    pub.publish(edo(19, std::vector<uint8_t>(19, 1)));
    check(pub.held() == 2, "the table process() is reading stays held");
    pub.publish(edo(31, std::vector<uint8_t>(31, 1)));
    check(pub.held() == 3, "tables published since process() last acquired stay held");
    check(pub.acquire().scale.size() == 31, "acquire returns the newest table");
    pub.publish(edo(53, std::vector<uint8_t>(53, 1)));
    check(pub.held() == 2, "tables older than the one process() acquired are freed");
    check(pub.acquire().scale.size() == 53, "acquire returns the newest table again");
}

// A UI thread publishing while an audio thread acquires and reads: every acquired table is whole.
void testPublisherAcrossThreads() {
    hi::dsp::TablePublisher pub(edo(12, kMajor));
    std::atomic<bool> started(false), done(false);
    long bad = 0, reads = 0;
    std::thread audio([&] {
        started.store(true, std::memory_order_release);
        while (!done.load(std::memory_order_acquire)) {
            const TuningTable& t = pub.acquire().scale;
            const int n = t.size();
            if (n < 1 || (int)t.allowed.size() != n || t.offsets[(size_t)(n - 1)] >= t.periodCents) ++bad;
            ++reads;
        }
    });
    while (!started.load(std::memory_order_acquire)) std::this_thread::yield();
    for (int i = 0; i < 4000; ++i) pub.publish(edo(1 + i % 120, std::vector<uint8_t>((size_t)(1 + i % 120), 1)));
    done.store(true, std::memory_order_release);
    audio.join();
    check(bad == 0, "every table the audio thread acquired while the UI thread published was whole");
    pub.acquire();
    pub.publish(edo(12, kMajor));
    check(pub.held() == 2, "once the audio thread moves on, every table before its last is freed");
}

} // namespace

namespace pqtests {
int run_tuning_table_tests() {
    failures = 0;
    testGeneratedTablesHoldInvariants();
    testCheckTableRejectsMalformed();
    testScale();
    testSettingsFallbacks();
    testMidpoints();
    testNearestAllowedNote();
    testBoundNote();
    testUnequalTableOrigin();
    testMoveBySteps();
    testPublisher();
    testPublisherAcrossThreads();
    if (failures) std::fprintf(stderr, "Tuning table tests: %d failed\n", failures);
    return failures ? 1 : 0;
}
}
