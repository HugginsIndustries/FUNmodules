#pragma once
// TuningTable: a tuning's notes in cents with its period, which of them the scale allows, and the
// quantizer latch's thresholds between them, built off the audio thread so the latch doesn't scan the
// scale. makeEqualTable builds EDO and non-octave tunings, and unequalTable unequal tunings, each a list of
// notes and a period, such as just intonation, historical temperaments and Scala files. Its lookups work in cents, so they hold for any tuning.
// tableForSettings places every tuning on its reference pitch (placeOnReference).
#include "ReferencePitch.hpp"
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace hi { namespace dsp {

// Two notes closer than this, in cents, are one note.
constexpr double kMinNoteGapCents = 0.01;

// Whether a period of periodCents is an octave, 2/1: within kMinNoteGapCents of 1200 cents, as one note is
// within that of another. An equal table's name, the Scale menu's 12-note presets and the period shift's "Octave
// shift" read it.
inline bool periodIsOctave(double periodCents) { return std::fabs(periodCents - 1200.0) < kMinNoteGapCents; }

// The most stickiness a boundary between two scale notes holds: 20 cents, or 40% of the narrowest
// interval between neighbouring notes of the tuning from one to the other, whichever is smaller. 40% keeps
// it below half of every interval, so at the most stickiness an input on a note still reaches it from
// either side, with a margin for the input's float rounding; in an equal tuning every interval is a step.
constexpr double kMaxStickinessCents = 20.0;
constexpr double kMaxStickinessOfInterval = 0.4;

// PolyQuanta's tuning modes, as patches save them in "tuningMode".
// An unequal tuning is a list of notes and a period (One Tuning menu in docs/design.md).
enum TuningMode { kTuningEdo = 0, kTuningNonOctave = 1, kTuningUnequal = 2 };

// A note of the tuning: entry `entry` of `offsets` in period `period`, since on a tuning with uneven
// intervals an entry alone doesn't give the pitch. The latch and the lookups below name notes this way,
// and order them by pitch: by period, then by entry.
struct TableNote {
    int entry = 0;
    int period = 0;
};
inline bool operator<(TableNote a, TableNote b) { return a.period != b.period ? a.period < b.period : a.entry < b.entry; }
inline bool operator==(TableNote a, TableNote b) { return a.period == b.period && a.entry == b.entry; }
inline bool operator!=(TableNote a, TableNote b) { return !(a == b); }

struct TuningTable {
    double periodCents = 1200.0;           // the period, above 0, with periodOct finite
    // The pitch of note 0 of period 0, in cents above 0 V, middle C, by Rack's standard, which every note and midpoint
    // counts from: in EDO and non-octave tunings, whose root moves the scale, step 0 moved within half a step of 0 V so a
    // step sits on the reference note, and in an unequal tuning, whose root moves the tuning, Root's 12-EDO pitch moved
    // so the note nearest the reference note sits on it (placeOnReference; Root moves unequal tunings and Reference
    // pitch in docs/design.md). 0 in every EDO whose step count is a multiple of 4 at an A4 reference.
    double originCents = 0.0;
    // The reference pitch's move from Rack's standard (referenceShiftCents), which the quantizer adds to the note it
    // plays, in cents, and in volts, as the engine adds it: 0 at A4 = 440 Hz, which changes no bit.
    double shiftCents = 0.0;
    float shiftVolts = 0.f;
    // The note on the reference note (placeOnReference), from which the menus name one period of notes: in an EDO or
    // non-octave tuning the one within half a step of 0, and in an unequal tuning the one at Root's 12-EDO pitch.
    TableNote onReference;
    // The tuning's notes in one period, in cents above note 0: ascending, offsets[0] == 0, every one below
    // periodCents, and no two within kMinNoteGapCents, the last and the next period's first included.
    std::vector<double> offsets;
    std::string name;                      // the tuning's name, such as "12-EDO"
    float periodOct = 1.f;                 // the period in octaves, in float: Pre's average step, the offsets' steps and the menus read it
    // Set only by makeEqualTable, whose EDO and non-octave steps are all the period over the note count, so moveBySteps
    // adds the steps' volts rather than finding the input's place among the notes. An unequal table is never flagged,
    // so a Scala import with even steps takes the general path.
    bool equal = false;
    // The scale, root applied, with at least one note: allowed[i] says whether note i is in it, and
    // nextUp[i] and nextDn[i] count the notes from note i to the next allowed note above and below it,
    // 1 to the note count.
    std::vector<uint8_t> allowed;
    std::vector<int> nextUp, nextDn;
    // The midpoints between note i and the next allowed note above and below it, in cents from the start
    // of note i's period (originCents plus whole periods), which the latch's thresholds start from. Counting from the note's own period
    // keeps a midpoint that a float input can sit on exactly, as the step latch's midpoints were, where
    // the notes' cents from 0 V would round: -300 cents between 14-EDO's notes -6 and -1 is one.
    std::vector<double> midUp, midDn;
    // The most stickiness the boundary between note i and the next allowed note above and below it holds,
    // in cents (kMaxStickinessCents), and the smallest of them over the scale's notes, the limit a
    // stickiness setting meets first, which the Stickiness menu's header shows.
    std::vector<double> maxStickUp, maxStickDn;
    double maxStickiness = kMaxStickinessCents;

    int size() const { return (int)offsets.size(); }
};

// Whether a root-relative mask plays as every note of an n-note tuning: when its length isn't n, or it
// has no note, since a scale always has at least one note (Scales keep a note in docs/design.md). The
// tables and the scale editors both read a mask this way.
bool playsEveryNote(const uint8_t* mask, int maskLen, int n);

// An equal tuning of n notes per period of periodCents, n >= 1, with the scale `mask` applied: entry i
// of the root-relative mask allows note (root + i) mod n, or every note when playsEveryNote. Step 0 is on 0 V until the
// table is placed on a reference (placeOnReference).
TuningTable makeEqualTable(int n, double periodCents, const uint8_t* mask, int maskLen, int root);

// An unequal tuning, built in or imported: its notes in cents above its first note, which is 0, with its
// period, holding TuningTable's invariants, and its name.
struct UnequalTuning {
    std::vector<double> offsets;
    double periodCents = 1200.0;
    std::string name;
};
inline bool operator==(const UnequalTuning& a, const UnequalTuning& b) {
    return a.offsets == b.offsets && a.periodCents == b.periodCents && a.name == b.name;
}
inline bool operator!=(const UnequalTuning& a, const UnequalTuning& b) { return !(a == b); }

// The table for an unequal tuning, moved so its first note sounds at Root's 12-EDO pitch, rootNote mod 12
// semitones above middle C, with the root-relative scale `mask` applied from its first note, or every note
// when playsEveryNote. Not yet placed on a reference (placeOnReference).
TuningTable unequalTable(const UnequalTuning& tuning, int rootNote, const uint8_t* mask, int maskLen);

// Places `t` on `reference` (Reference pitch in docs/design.md): moves its origin so the note nearest the reference
// note by Rack's standard (referenceNoteCents), the upper one on a tie within 1e-9 cents, sits on it, sets onReference
// to that note, and sets the reference's shift. In an EDO or non-octave tuning every step is alike, so the step on the
// reference note, its pitch class at an A4 reference round(3N/4), is the note there.
void placeOnReference(TuningTable& t, const ReferencePitch& reference);

// The table for PolyQuanta's tuning settings (TuningMode), placed on `reference`, by default a new module's, A4 =
// 440 Hz, with the quantizer's fallbacks: 12 steps for an unset EDO, and every step allowed when the mask plays every
// note. A non-octave tuning plays its settings, which TuningSettings default to Carlos Alpha.
TuningTable tableForSettings(int tuningMode, int edo, int nonOctaveSteps, float nonOctavePeriodOct, const UnequalTuning& unequal,
                             int rootNote, const std::vector<uint8_t>& mask, const ReferencePitch& reference = ReferencePitch());

// Sets the table's scale: `allowed` from the root-relative mask as makeEqualTable describes, and
// nextUp, nextDn, midUp, midDn, maxStickUp, maxStickDn and maxStickiness from it.
void setScale(TuningTable& t, const uint8_t* mask, int maskLen, int root);

// The tables the quantizer plays from: the tuning with its scale, and the same tuning with every note allowed, which a
// glide with Every note on plays while its slew is behind (Slew options in docs/design.md). Both hold the same notes,
// so a TableNote names the same note in each.
struct QuantizerTables {
    TuningTable scale;
    TuningTable everyNote;
};

// The quantizer's tables for the table `scale`: it, and a copy of it with every note allowed.
QuantizerTables quantizerTables(TuningTable scale);

// The first invariant of TuningTable that `t` breaks, in a few words, or nullptr when it holds them all.
const char* checkTable(const TuningTable& t);

// A note's number across periods, period * size() + entry, which in an equal tuning is its step, and the
// note a number names.
inline int noteNumber(TableNote k, const TuningTable& t) { return k.period * t.size() + k.entry; }
inline TableNote noteOfNumber(int number, const TuningTable& t) {
    const int n = t.size();
    TableNote k;
    k.entry = number % n;
    if (k.entry < 0) k.entry += n;
    k.period = (number - k.entry) / n;
    return k;
}

// The tuning's notes per octave, its note count over its period in octaves: a step of an EDO or non-octave tuning in
// octaves is its inverse, which moveBySteps adds in an equal table.
inline float stepsPerOctave(const TuningTable& t) { return (float)t.size() / t.periodOct; }
// The tuning's average step in cents, its period over its note count: an EDO's step, and in an unequal tuning the size
// the latch's direction sizes, DEPTH's conversion between cents and steps and its depth at 0% strength take.
inline double averageStepCents(const TuningTable& t) { return t.periodCents / (double)t.size(); }

// The whole steps a STEP knob at `periods` of the tuning plays and reads, in a tuning of `notesPerPeriod` notes: the
// step nearest its share of the period, so a knob keeps its share across a tuning change as it is, and plays the new
// tuning's nearest step (Offsets in steps in docs/design.md): +7 steps of 12-EDO play +8 of Bohlen-Pierce.
inline int offsetSteps(float periods, int notesPerPeriod) { return (int)std::round(periods * (float)notesPerPeriod); }

// moveBySteps's move in a table that isn't equal: the input's place among the notes, and the same place `steps`
// notes away.
float moveThroughNotes(float volts, int steps, const TuningTable& t);

// The input `volts` moved `steps` notes through the tuning, keeping its fraction of the way from the note at or
// below it to the next note, so an input on a note lands on the note `steps` away and one between two notes keeps
// its place between the two it moves to (Offsets in steps in docs/design.md). In an equal table it adds the steps'
// volts, and 0 steps returns the input. Inline, since the engine calls it for every channel on every sample, so a
// channel with no offset or in an equal tuning makes no call.
inline float moveBySteps(float volts, int steps, const TuningTable& t) {
    if (steps == 0) return volts;
    if (t.equal) return volts + (float)steps / stepsPerOctave(t);
    return moveThroughNotes(volts, steps, t);
}

// A note's pitch in cents above 0 V, and in volts, converted to float once: the one conversion every
// note plays with, by Rack's standard, before the reference's shift. With originCents 0, as in 12-EDO at an A4
// reference, adding it changes no bit.
inline double noteCents(TableNote k, const TuningTable& t) {
    return t.originCents + (double)k.period * t.periodCents + t.offsets[(size_t)k.entry];
}
inline float noteVolts(TableNote k, const TuningTable& t) { return (float)(noteCents(k, t) / 1200.0); }

// The next allowed note above k (dir > 0) or below it (dir < 0), across a period boundary when it is there.
inline TableNote nextAllowedNote(TableNote k, int dir, const TuningTable& t) {
    const int n = t.size();
    if (dir > 0) {
        k.entry += t.nextUp[(size_t)k.entry];
        if (k.entry >= n) { k.entry -= n; ++k.period; }
    } else {
        k.entry -= t.nextDn[(size_t)k.entry];
        if (k.entry < 0) { k.entry += n; --k.period; }
    }
    return k;
}

// Whether an input of `volts` is on a midpoint at `midCents`: a float can't hold most midpoints exactly, so
// the float nearest one is on it. The nearest-note lookup picks by its tie rule there and the latch holds
// there, so the float's rounding never decides the note a tuned input at a midpoint, such as A# into
// C major, plays.
inline bool onMidpoint(float volts, double midCents) { return (float)(midCents / 1200.0) == volts; }

// The allowed note nearest `volts`: of the allowed notes either side of the input, the one on the input's
// side of their midpoint. On the midpoint (onMidpoint) the upper note wins, except below 0 V between
// notes an odd number of notes apart, where the lower one does, as the step quantizer's rounding of half
// steps away from 0 chose.
// It searches the notes in O(log n).
TableNote nearestAllowedNote(float volts, const TuningTable& t);

}} // namespace hi::dsp
