// Tuning tables: the equal-tuning generator, the invariant check, the cents snap and the step lookups.
#include "TuningTable.hpp"
#include <algorithm>
#include <cmath>

namespace hi { namespace dsp {

namespace {

int wrapIndex(int i, int n) {
    const int r = i % n;
    return r < 0 ? r + n : r;
}

// Notes are numbered across periods: note i of period p is note p * n + i, so in an equal tuning a
// note's number is its step.
int periodOf(int note, int n) {
    return (note - wrapIndex(note, n)) / n;
}

double centsOf(const TuningTable& t, int note) {
    const int n = t.size();
    return (double)periodOf(note, n) * t.periodCents + t.offsets[(size_t)wrapIndex(note, n)];
}

// The note at or below `cents`.
int noteAtOrBelow(const TuningTable& t, double cents) {
    double period = std::floor(cents / t.periodCents);
    double rem = cents - period * t.periodCents;
    if (rem >= t.periodCents) { period += 1.0; rem -= t.periodCents; }
    else if (rem < 0.0) { period -= 1.0; rem += t.periodCents; }
    // offsets[0] == 0 <= rem, so the note is in this period
    const int i = (int)(std::upper_bound(t.offsets.begin(), t.offsets.end(), rem) - t.offsets.begin()) - 1;
    return (int)period * t.size() + i;
}

// The note at or above `cents`.
int noteAtOrAbove(const TuningTable& t, double cents) {
    const int note = noteAtOrBelow(t, cents);
    return centsOf(t, note) < cents ? note + 1 : note;
}

bool anyAllowed(const TuningTable& t) {
    return t.nextUp[0] != 0;
}

// The allowed note at or below `note`, and at or above it; each needs a note to be allowed.
int allowedAtOrBelow(const TuningTable& t, int note) {
    const int i = wrapIndex(note, t.size());
    return t.allowed[(size_t)i] ? note : note - t.nextDn[(size_t)i];
}
int allowedAtOrAbove(const TuningTable& t, int note) {
    const int i = wrapIndex(note, t.size());
    return t.allowed[(size_t)i] ? note : note + t.nextUp[(size_t)i];
}

// The bound shared by snapTable and snapEDO: `note` above `top` becomes the highest allowed note from
// top down to `bottom`, or top when none is allowed there; below `bottom` mirrors it.
int boundNote(const TuningTable& t, int note, int top, int bottom) {
    if (note > top) {
        if (!anyAllowed(t)) return top;
        const int below = allowedAtOrBelow(t, top);
        return below >= bottom ? below : top;
    }
    if (note < bottom) {
        if (!anyAllowed(t)) return bottom;
        const int above = allowedAtOrAbove(t, bottom);
        return above <= top ? above : bottom;
    }
    return note;
}

// The step lookups' nearest allowed step: from s0 = round(fs), the next allowed step either side; the
// nearer by float distance wins, on a tie the one fewer steps from s0, and the upper one when that ties.
// This is the choice the linear scans made, which tried the candidates outward from s0, upward first,
// and kept the first of equally near ones.
int nearestFrom(int s0, float fs, const TuningTable& t) {
    const int i = wrapIndex(s0, t.size());
    if (t.allowed[(size_t)i] || t.nextUp[(size_t)i] == 0) return s0;   // on the scale, or nothing allowed
    const int kUp = t.nextUp[(size_t)i], kDn = t.nextDn[(size_t)i];
    const int up = s0 + kUp, dn = s0 - kDn;
    const float dUp = std::fabs(fs - (float)up), dDn = std::fabs(fs - (float)dn);
    if (dUp != dDn) return dUp < dDn ? up : dn;
    return kUp <= kDn ? up : dn;
}

} // namespace

TuningTable makeEqualTable(int n, double periodCents, const uint8_t* mask, int maskLen, int root) {
    TuningTable t;
    t.periodCents = periodCents;
    t.periodOct = (float)(periodCents / 1200.0);
    t.offsets.resize((size_t)n);
    for (int i = 0; i < n; ++i) t.offsets[(size_t)i] = (double)i * periodCents / (double)n;
    t.name = std::to_string(n) + (periodCents == 1200.0 ? "-EDO" : "-TET");
    setScale(t, mask, maskLen, root);
    return t;
}

TuningTable tableForSettings(int tuningMode, int edo, int tetSteps, float tetPeriodOct, int rootNote,
                             bool useCustomScale, const std::vector<uint8_t>& mask) {
    int n;
    float periodOct;
    if (tuningMode == 0) {
        n = edo > 0 ? edo : 12;
        periodOct = 1.f;
    } else {
        n = tetSteps > 0 ? tetSteps : 9;
        periodOct = tetPeriodOct > 0.f ? tetPeriodOct : std::log2(3.f / 2.f);
    }
    const bool useMask = useCustomScale && (int)mask.size() == n;
    return makeEqualTable(n, 1200.0 * (double)periodOct, useMask ? mask.data() : nullptr,
                          useMask ? n : 0, rootNote);
}

void setScale(TuningTable& t, const uint8_t* mask, int maskLen, int root) {
    const int n = t.size();
    t.allowed.assign((size_t)n, 1);
    if (mask && maskLen == n)
        for (int i = 0; i < n; ++i) t.allowed[(size_t)i] = mask[wrapIndex(i - root, n)] != 0 ? 1 : 0;
    t.nextUp.assign((size_t)n, 0);
    t.nextDn.assign((size_t)n, 0);
    for (int i = 0; i < n; ++i) {
        for (int k = 1; k <= n; ++k) if (t.allowed[(size_t)wrapIndex(i + k, n)]) { t.nextUp[(size_t)i] = k; break; }
        for (int k = 1; k <= n; ++k) if (t.allowed[(size_t)wrapIndex(i - k, n)]) { t.nextDn[(size_t)i] = k; break; }
    }
}

const char* checkTable(const TuningTable& t) {
    if (!(t.periodCents > 0.0)) return "the period is not above 0";
    if (t.offsets.empty()) return "there are no notes";
    if (t.offsets[0] != 0.0) return "the first note is not 0 cents";
    for (size_t i = 1; i < t.offsets.size(); ++i)
        if (!(t.offsets[i] > t.offsets[i - 1])) return "the notes are not ascending";
    if (!(t.offsets.back() < t.periodCents)) return "the last note is not below the period";
    for (size_t i = 1; i < t.offsets.size(); ++i)
        if (t.offsets[i] - t.offsets[i - 1] < kMinNoteGapCents) return "two notes are within 0.01 cents";
    if (t.periodCents - t.offsets.back() < kMinNoteGapCents) return "the last note is within 0.01 cents of the period";
    if (t.allowed.size() != t.offsets.size() || t.nextUp.size() != t.offsets.size() || t.nextDn.size() != t.offsets.size())
        return "the scale doesn't have one entry per note";
    return nullptr;
}

float snapTable(float volts, const TuningTable& t, float boundLimit, bool boundToLimit) {
    const double cents = (double)volts * 1200.0;
    const int at = noteAtOrBelow(t, cents);
    int lo = at, hi = at + 1;                          // no note allowed: the nearest note
    if (anyAllowed(t)) {
        lo = allowedAtOrBelow(t, at);
        hi = at + t.nextUp[(size_t)wrapIndex(at, t.size())];
    }
    int note = (centsOf(t, hi) - cents <= cents - centsOf(t, lo) + kTieCents) ? hi : lo;
    if (boundToLimit) {
        const double limit = (double)boundLimit * 1200.0;
        note = boundNote(t, note, noteAtOrBelow(t, limit), noteAtOrAbove(t, -limit));
    }
    return (float)(centsOf(t, note) / 1200.0);
}

bool isAllowedStep(int s, const TuningTable& t) {
    return t.allowed[(size_t)wrapIndex(s, t.size())] != 0;
}

int nextAllowedStep(int start, int dir, const TuningTable& t) {
    if (dir == 0) return start;
    const int i = wrapIndex(start, t.size());
    return dir > 0 ? start + t.nextUp[(size_t)i] : start - t.nextDn[(size_t)i];
}

int nearestAllowedStep(float fs, const TuningTable& t) {
    return nearestFrom((int)std::round(fs), fs, t);
}

float snapEDO(float volts, const TuningTable& t, float boundLimit, bool boundToLimit) {
    const float stepsPerVolt = (float)t.size() / t.periodOct;
    const float rawSteps = volts * stepsPerVolt;
    int quantStep = nearestFrom((int)std::round(rawSteps), rawSteps, t);
    if (boundToLimit) {
        const int maxStep = (int)std::floor(boundLimit * stepsPerVolt);
        quantStep = boundNote(t, quantStep, maxStep, -maxStep);
    }
    return (float)quantStep / stepsPerVolt;
}

// Here rather than beside QuantConfig's users, so the compiler can inline the table lookups into them.
float snapEDO(float volts, const QuantConfig& qc, float boundLimit, bool boundToLimit) {
    return snapEDO(volts, *qc.table, boundLimit, boundToLimit);
}

bool isAllowedStep(int s, const QuantConfig& qc) {
    return isAllowedStep(s, *qc.table);
}

int nextAllowedStep(int start, int dir, const QuantConfig& qc) {
    return nextAllowedStep(start, dir, *qc.table);
}

int nearestAllowedStep(float fs, const QuantConfig& qc) {
    return nearestAllowedStep(fs, *qc.table);
}

}} // namespace hi::dsp
