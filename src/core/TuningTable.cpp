// Tuning tables: the equal-tuning generator, the scale arrays, the invariant check, the nearest allowed
// note in cents and the bound on Pre's nudges.
#include "TuningTable.hpp"
#include <algorithm>
#include <cmath>

namespace hi { namespace dsp {

namespace {

int wrapIndex(int i, int n) {
    const int r = i % n;
    return r < 0 ? r + n : r;
}

// The note at or below `cents`, counted from the table's origin.
TableNote noteAtOrBelow(const TuningTable& t, double cents) {
    const double fromOrigin = cents - t.originCents;
    double period = std::floor(fromOrigin / t.periodCents);
    double rem = fromOrigin - period * t.periodCents;
    if (rem >= t.periodCents) { period += 1.0; rem -= t.periodCents; }
    else if (rem < 0.0) { period -= 1.0; rem += t.periodCents; }
    // offsets[0] == 0 <= rem, so the note is in this period
    TableNote k;
    k.entry = (int)(std::upper_bound(t.offsets.begin(), t.offsets.end(), rem) - t.offsets.begin()) - 1;
    k.period = (int)period;
    return k;
}

// The note at or above `cents`.
TableNote noteAtOrAbove(const TuningTable& t, double cents) {
    TableNote k = noteAtOrBelow(t, cents);
    if (noteCents(k, t) < cents && ++k.entry == t.size()) { k.entry = 0; ++k.period; }
    return k;
}

// The allowed note at or below k, and at or above it.
TableNote allowedAtOrBelow(TableNote k, const TuningTable& t) {
    return t.allowed[(size_t)k.entry] ? k : nextAllowedNote(k, -1, t);
}
TableNote allowedAtOrAbove(TableNote k, const TuningTable& t) {
    return t.allowed[(size_t)k.entry] ? k : nextAllowedNote(k, +1, t);
}

} // namespace

bool playsEveryNote(const uint8_t* mask, int maskLen, int n) {
    if (!mask || maskLen != n) return true;
    for (int i = 0; i < n; ++i) if (mask[i] != 0) return false;
    return true;
}

TuningTable makeEqualTable(int n, double periodCents, const uint8_t* mask, int maskLen, int root) {
    TuningTable t;
    t.periodCents = periodCents;
    t.periodOct = (float)(periodCents / 1200.0);
    t.equal = true;
    t.offsets.resize((size_t)n);
    for (int i = 0; i < n; ++i) t.offsets[(size_t)i] = (double)i * periodCents / (double)n;
    t.name = std::to_string(n) + (periodIsOctave(periodCents) ? "-EDO" : "-step non-octave");
    setScale(t, mask, maskLen, root);
    return t;
}

TuningTable unequalTable(const UnequalTuning& tuning, int rootNote, const uint8_t* mask, int maskLen) {
    TuningTable t;
    t.periodCents = tuning.periodCents;
    t.periodOct = (float)(tuning.periodCents / 1200.0);
    t.originCents = 100.0 * (double)wrapIndex(rootNote, 12);
    t.offsets = tuning.offsets;
    t.name = tuning.name;
    setScale(t, mask, maskLen, 0);
    return t;
}

TuningTable tableForSettings(int tuningMode, int edo, int nonOctaveSteps, float nonOctavePeriodOct, const UnequalTuning& unequal,
                             int rootNote, const std::vector<uint8_t>& mask) {
    if (tuningMode == kTuningUnequal) return unequalTable(unequal, rootNote, mask.data(), (int)mask.size());
    int n;
    float periodOct;
    if (tuningMode == kTuningEdo) {
        n = edo > 0 ? edo : 12;
        periodOct = 1.f;
    } else {
        n = nonOctaveSteps;
        periodOct = nonOctavePeriodOct;
    }
    return makeEqualTable(n, 1200.0 * (double)periodOct, mask.data(), (int)mask.size(), rootNote);
}

QuantizerTables quantizerTables(TuningTable scale) {
    QuantizerTables t;
    t.everyNote = scale;
    setScale(t.everyNote, nullptr, 0, 0);                  // no mask plays every note
    t.scale = std::move(scale);
    return t;
}

void setScale(TuningTable& t, const uint8_t* mask, int maskLen, int root) {
    const int n = t.size();
    t.allowed.assign((size_t)n, 1);
    if (!playsEveryNote(mask, maskLen, n))
        for (int i = 0; i < n; ++i) t.allowed[(size_t)i] = mask[wrapIndex(i - root, n)] != 0 ? 1 : 0;
    t.nextUp.assign((size_t)n, 0);
    t.nextDn.assign((size_t)n, 0);
    for (int i = 0; i < n; ++i) {
        for (int k = 1; k <= n; ++k) if (t.allowed[(size_t)wrapIndex(i + k, n)]) { t.nextUp[(size_t)i] = k; break; }
        for (int k = 1; k <= n; ++k) if (t.allowed[(size_t)wrapIndex(i - k, n)]) { t.nextDn[(size_t)i] = k; break; }
    }
    t.midUp.assign((size_t)n, 0.0);
    t.midDn.assign((size_t)n, 0.0);
    // The two offsets are summed before the period, not added to the neighbour's noteCents, so a midpoint
    // that is exact, such as 0 cents between 7-EDO's notes -1 and 1, comes out exact.
    for (int i = 0; i < n; ++i) {
        TableNote k;
        k.entry = i;
        const TableNote up = nextAllowedNote(k, +1, t), dn = nextAllowedNote(k, -1, t);
        t.midUp[(size_t)i] = 0.5 * (t.offsets[(size_t)i] + t.offsets[(size_t)up.entry] + (double)up.period * t.periodCents);
        t.midDn[(size_t)i] = 0.5 * (t.offsets[(size_t)i] + t.offsets[(size_t)dn.entry] + (double)dn.period * t.periodCents);
    }
    // The interval from each note to the next one up, and the stickiness limit of each boundary from the
    // narrowest of them that the boundary's two notes span (kMaxStickinessCents)
    std::vector<double> interval((size_t)n);
    for (int i = 0; i < n; ++i)
        interval[(size_t)i] = (i + 1 < n ? t.offsets[(size_t)i + 1] : t.periodCents) - t.offsets[(size_t)i];
    auto limitOver = [&](int first, int count) {
        double narrowest = interval[(size_t)wrapIndex(first, n)];
        for (int k = 1; k < count; ++k) narrowest = std::min(narrowest, interval[(size_t)wrapIndex(first + k, n)]);
        return std::min(kMaxStickinessCents, kMaxStickinessOfInterval * narrowest);
    };
    t.maxStickUp.assign((size_t)n, 0.0);
    t.maxStickDn.assign((size_t)n, 0.0);
    t.maxStickiness = kMaxStickinessCents;
    for (int i = 0; i < n; ++i) {
        t.maxStickUp[(size_t)i] = limitOver(i, t.nextUp[(size_t)i]);
        t.maxStickDn[(size_t)i] = limitOver(i - t.nextDn[(size_t)i], t.nextDn[(size_t)i]);
        if (t.allowed[(size_t)i]) t.maxStickiness = std::min(t.maxStickiness, t.maxStickUp[(size_t)i]);
    }
}

const char* checkTable(const TuningTable& t) {
    if (!(t.periodCents > 0.0)) return "the period is not above 0";
    if (!std::isfinite(t.periodCents) || !std::isfinite(t.periodOct)) return "the period is too large";
    if (t.offsets.empty()) return "there are no notes";
    if (t.offsets[0] != 0.0) return "the first note is not 0 cents";
    for (size_t i = 1; i < t.offsets.size(); ++i)
        if (!(t.offsets[i] > t.offsets[i - 1])) return "the notes are not ascending";
    if (!(t.offsets.back() < t.periodCents)) return "the last note is not below the period";
    for (size_t i = 1; i < t.offsets.size(); ++i)
        if (t.offsets[i] - t.offsets[i - 1] < kMinNoteGapCents) return "two notes are within 0.01 cents";
    if (t.periodCents - t.offsets.back() < kMinNoteGapCents) return "the last note is within 0.01 cents of the period";
    const size_t n = t.offsets.size();
    if (t.allowed.size() != n || t.nextUp.size() != n || t.nextDn.size() != n || t.midUp.size() != n || t.midDn.size() != n ||
        t.maxStickUp.size() != n || t.maxStickDn.size() != n)
        return "the scale doesn't have one entry per note";
    if (std::all_of(t.allowed.begin(), t.allowed.end(), [](uint8_t a) { return a == 0; })) return "the scale has no notes";
    return nullptr;
}

TableNote nearestAllowedNote(float volts, const TuningTable& t) {
    const double cents = (double)volts * 1200.0;
    const TableNote at = noteAtOrBelow(t, cents);
    const TableNote lo = allowedAtOrBelow(at, t);
    const TableNote hi = nextAllowedNote(at, +1, t);
    const double mid = t.originCents + (double)lo.period * t.periodCents + t.midUp[(size_t)lo.entry];
    if (onMidpoint(volts, mid))
        return ((noteNumber(hi, t) - noteNumber(lo, t)) % 2 != 0 && mid < 0.0) ? lo : hi;
    return cents > mid ? hi : lo;
}

float moveThroughNotes(float volts, int steps, const TuningTable& t) {
    // The input's place among the notes: the note at or below it, and its fraction of the way to the next one
    const double cents = (double)volts * 1200.0;
    const TableNote at = noteAtOrBelow(t, cents);
    const double from = noteCents(at, t);
    const double fraction = (cents - from) / (noteCents(noteOfNumber(noteNumber(at, t) + 1, t), t) - from);
    // The same place `steps` notes away
    const int to = noteNumber(at, t) + steps;
    const double toCents = noteCents(noteOfNumber(to, t), t);
    return (float)((toCents + fraction * (noteCents(noteOfNumber(to + 1, t), t) - toCents)) / 1200.0);
}

NoteBounds noteBounds(float centerVolts, float limitVolts, const TuningTable& t) {
    const double center = (double)centerVolts * 1200.0, limit = (double)limitVolts * 1200.0;
    NoteBounds b;
    b.top = noteAtOrBelow(t, center + limit);
    b.bottom = noteAtOrAbove(t, center - limit);
    return b;
}

TableNote boundNote(TableNote k, const NoteBounds& b, const TuningTable& t) {
    if (b.top < k) {
        const TableNote below = allowedAtOrBelow(b.top, t);
        return below < b.bottom ? b.top : below;
    }
    if (k < b.bottom) {
        const TableNote above = allowedAtOrAbove(b.bottom, t);
        return b.top < above ? b.bottom : above;
    }
    return k;
}

}} // namespace hi::dsp
