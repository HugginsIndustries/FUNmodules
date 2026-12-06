#pragma once
// TuningTable: a tuning's notes in cents with its period, and which of them the scale allows, built
// off the audio thread so the quantizer's lookups don't scan the scale. makeEqualTable builds EDO and
// TET tunings; unequal tunings, such as Scala files, can fill the same table.
//
// Two kinds of lookup read it:
//   - snapTable works in cents and holds for any tuning;
//   - the step lookups (isAllowedStep, nextAllowedStep, nearestAllowedStep, snapEDO) treat note i as
//     step i of an equal tuning and keep the step quantizer's float arithmetic, so they give exactly
//     the steps and voltages of the linear searches they replace.
#include <cstdint>
#include <string>
#include <vector>

namespace hi { namespace dsp {

// Two notes closer than this, in cents, are one note.
constexpr double kMinNoteGapCents = 0.01;
// snapTable counts two notes as equally near when their distances differ by no more than this, in cents,
// so the rounding in a table's offsets doesn't decide an exact tie.
constexpr double kTieCents = 1e-9;

struct TuningTable {
    double periodCents = 1200.0;           // the period, above 0
    // The tuning's notes in one period, in cents above note 0, which sounds at 0 V: ascending,
    // offsets[0] == 0, every one below periodCents, and no two within kMinNoteGapCents, the last and
    // the next period's first included.
    std::vector<double> offsets;
    std::string name;                      // the tuning's name, such as "12-EDO"
    float periodOct = 1.f;                 // the period in octaves, as the step lookups' float arithmetic uses it
    // The scale, root applied, with at least one note: allowed[i] says whether note i is in it, and
    // nextUp[i] and nextDn[i] count the notes from note i to the next allowed note above and below it,
    // 1 to the note count.
    std::vector<uint8_t> allowed;
    std::vector<int> nextUp, nextDn;

    int size() const { return (int)offsets.size(); }
};

// Whether a root-relative mask plays as every note of an n-note tuning: when its length isn't n, or it
// has no note, since a scale always has at least one note (Scales keep a note in docs/design.md). The
// tables and the scale editors both read a mask this way.
bool playsEveryNote(const uint8_t* mask, int maskLen, int n);

// An equal tuning of n notes per period of periodCents, n >= 1, with the scale `mask` applied: entry i
// of the root-relative mask allows note (root + i) mod n, or every note when playsEveryNote.
TuningTable makeEqualTable(int n, double periodCents, const uint8_t* mask, int maskLen, int root);

// The table for PolyQuanta's tuning settings, with the quantizer's fallbacks: 12 steps for an unset EDO,
// 9 steps and a period of log2(3/2) octaves for an unset TET, and every step allowed when the custom
// scale is off or its mask plays every note.
TuningTable tableForSettings(int tuningMode, int edo, int tetSteps, float tetPeriodOct, int rootNote,
                             bool useCustomScale, const std::vector<uint8_t>& mask);

// Sets the table's scale: `allowed` from the root-relative mask as makeEqualTable describes, and
// nextUp and nextDn from it.
void setScale(TuningTable& t, const uint8_t* mask, int maskLen, int root);

// The first invariant of TuningTable that `t` breaks, in a few words, or nullptr when it holds them all.
const char* checkTable(const TuningTable& t);

// Snaps volts to the nearest allowed note, in cents: the note at or below the input and the next one,
// across a period boundary either way, then the next allowed note below and above those; the nearer
// wins, the upper one on a tie (within kTieCents). With boundToLimit, a note above the highest note
// within +boundLimit volts becomes the highest allowed note from there down to the lowest note within
// -boundLimit, or that highest note when none is allowed there, and below mirrors it.
float snapTable(float volts, const TuningTable& t, float boundLimit = 10.f, bool boundToLimit = false);

// Step lookups for an equal tuning. They give exactly what the step quantizer's linear searches gave.
// Whether step s is in the scale.
bool isAllowedStep(int s, const TuningTable& t);
// The next allowed step above start (dir > 0) or below it (dir < 0), or start when dir is 0.
int nextAllowedStep(int start, int dir, const TuningTable& t);
// The allowed step nearest fs, in fractional steps, chosen as the scan out from round(fs) chose it: the
// nearer by float distance, on a tie the one nearer round(fs), and upward when that ties too. So an
// exact tie goes upward, except at a midpoint on a half step below 0, where round() takes the step
// below.
int nearestAllowedStep(float fs, const TuningTable& t);
// Snaps volts to the nearest allowed step, with the step quantizer's float arithmetic. With
// boundToLimit, a step above the highest step within +boundLimit volts becomes the highest allowed step
// from there down to its negative, or that highest step when none is allowed there; below mirrors it.
float snapEDO(float volts, const TuningTable& t, float boundLimit = 10.f, bool boundToLimit = false);

// The step quantizer's view of the published table for one process() call: the step count and period
// that its float arithmetic uses, and the table, which holds the scale with the root applied.
// QuantLatch.hpp's quantConfig() builds it.
struct QuantConfig {
    int edo = 12;
    float periodOct = 1.f;
    const TuningTable* table = nullptr;   // must be set
};

// The step lookups above, through the quantizer's view of the table.
float snapEDO(float volts, const QuantConfig& qc, float boundLimit = 10.f, bool boundToLimit = false);
int nextAllowedStep(int start, int dir, const QuantConfig& qc);
int nearestAllowedStep(float fs, const QuantConfig& qc);

}} // namespace hi::dsp
