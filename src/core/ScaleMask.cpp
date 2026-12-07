#include "ScaleMask.hpp"
#include "CentsText.hpp"
#include "TuningPresets.hpp"
#include "TuningTable.hpp"
#include <algorithm>
#include <cmath>

namespace hi { namespace music {

static int wrapStep(int step, int N) {
    const int r = step % N;
    return r < 0 ? r + N : r;
}

NearestNote nearestNoteOf(double semis) {
    const double nearest = std::floor(semis + 0.5 + 1e-9);
    NearestNote out;
    out.pitchClass = wrapStep((int)nearest, 12);
    out.offsetSemis = (float)(semis - nearest);
    return out;
}

NearestNote nearestNote(int step, int N, float periodOct) {
    return nearestNoteOf((double)step * 12.0 * (double)periodOct / (double)N);
}

NearestNote degreeNote(int row, int root, int N, float periodOct) {
    return nearestNote(wrapStep(row + root, N), N, periodOct);
}

NearestNote unequalDegreeNote(int row, int rootNote, const std::vector<double>& offsets) {
    return nearestNoteOf((100.0 * (double)wrapStep(rootNote, 12) + offsets[(size_t)row]) / 100.0);
}

const char* noteName(int pitchClass) {
    static const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return kNames[wrapStep(pitchClass, 12)];
}

std::string noteLabel(int number, const NearestNote& note) {
    const std::string name = noteName(note.pitchClass);
    const double cents = (double)note.offsetSemis * 100.0;
    if (hi::ui::roundsToZeroCents(cents)) return std::to_string(number) + " (" + name + ")";
    return std::to_string(number) + " (" + name + " " + hi::ui::centsText(cents, true) + ")";
}

namespace mask {
std::vector<uint8_t> current(const std::vector<uint8_t>& mask, int N) {
    return hi::dsp::playsEveryNote(mask.data(), (int)mask.size(), N) ? full(N) : mask;
}

bool isOn(const std::vector<uint8_t>& mask, int N, int row) {
    return hi::dsp::playsEveryNote(mask.data(), (int)mask.size(), N) || mask[(size_t)row] != 0;
}

std::vector<uint8_t> fromPreset(const Scale& scale, int N) {
    std::vector<uint8_t> out = scale.mask;
    out.resize((size_t)N, 0);
    return out;
}

std::vector<uint8_t> fromSteps(const std::vector<int>& steps, int N) {
    std::vector<uint8_t> out((size_t)N, 0);
    for (int s : steps) if (s >= 0 && s < N) out[(size_t)s] = 1;
    return out;
}

std::vector<uint8_t> aligned12(int N) {
    std::vector<uint8_t> out((size_t)N, 0);
    for (int d = 0; d < N; ++d) {
        bool aligned;
        if (N % 12 == 0) {
            aligned = (d % (N / 12)) == 0;
        } else {
            const float cents = 1200.0f * (float)d / (float)N;
            const float semitoneCents = 100.0f * std::round(cents / 100.0f);
            aligned = std::fabs(cents - semitoneCents) < 5.0f;
        }
        out[(size_t)d] = aligned ? 1 : 0;
    }
    return out;
}

std::vector<uint8_t> full(int N) {
    return std::vector<uint8_t>((size_t)N, 1);
}

std::vector<uint8_t> rootOnly(int N) {
    std::vector<uint8_t> out((size_t)N, 0);
    out[0] = 1;
    return out;
}

bool canInvert(const std::vector<uint8_t>& mask, int N) {
    const std::vector<uint8_t> cur = current(mask, N);
    return std::find(cur.begin(), cur.end(), 0) != cur.end();
}

std::vector<uint8_t> inverted(const std::vector<uint8_t>& mask, int N) {
    std::vector<uint8_t> out = current(mask, N);
    if (!canInvert(out, N)) return out;
    for (auto& bit : out) bit = bit ? 0 : 1;
    return out;
}

bool canToggle(const std::vector<uint8_t>& mask, int N, int row) {
    if (row < 0 || row >= N) return false;
    const std::vector<uint8_t> cur = current(mask, N);
    return !cur[(size_t)row] || std::count_if(cur.begin(), cur.end(), [](uint8_t b) { return b != 0; }) > 1;
}

std::vector<uint8_t> toggled(const std::vector<uint8_t>& mask, int N, int row) {
    std::vector<uint8_t> out = current(mask, N);
    if (canToggle(out, N, row)) out[(size_t)row] = out[(size_t)row] ? 0 : 1;
    return out;
}

Retuned retuned(const std::vector<uint8_t>& mask, int root, int Nsrc, int Ndst) {
    auto nearestStep = [Nsrc, Ndst](int step) { return (int)std::round((double)step * (double)Ndst / (double)Nsrc); };
    Retuned out;
    const int oldRoot = wrapStep(root, Nsrc);
    out.root = wrapStep(nearestStep(oldRoot), Ndst);
    const std::vector<uint8_t> src = current(mask, Nsrc);
    if (std::find(src.begin(), src.end(), 0) == src.end()) {   // every note plays
        out.mask = full(Ndst);
        return out;
    }
    // Each note from its own pitch, root + i, so rounding the root and the degree apart can't add their errors
    out.mask.assign((size_t)Ndst, 0);
    for (int i = 0; i < Nsrc; ++i) if (src[(size_t)i]) {
        out.mask[(size_t)wrapStep(nearestStep(oldRoot + i) - out.root, Ndst)] = 1;
    }
    return out;
}

TuningShape shapeOf(const hi::dsp::TuningTable& table, bool rootMovesTuning) {
    TuningShape s;
    s.offsets = table.offsets;
    s.periodCents = table.periodCents;
    s.rootMovesTuning = rootMovesTuning;
    return s;
}

// Ties within this, in steps or cents, count as ties, so a value that is half a step from two notes in exact
// arithmetic picks the upper one whichever way its last bit rounds, as it may under the plugin's
// -funsafe-math-optimizations.
static const double kTie = 1e-9;

// The nearest whole number to `x`, the upper one on a tie.
static int roundHalfUp(double x) { return (int)std::floor(x + 0.5 + kTie); }

// The note of `t` nearest `cents` above its first note, around the period, the upper one on a tie.
static int nearestEntry(const TuningShape& t, double cents) {
    double x = std::fmod(cents, t.periodCents);
    if (x < 0.0) x += t.periodCents;
    const int n = (int)t.offsets.size();
    // offsets[0] == 0 <= x, so a note is at or below it
    const int below = (int)(std::upper_bound(t.offsets.begin(), t.offsets.end(), x) - t.offsets.begin()) - 1;
    const double above = below + 1 < n ? t.offsets[(size_t)below + 1] : t.periodCents;
    return (above - x <= x - t.offsets[(size_t)below] + kTie) ? (below + 1) % n : below;
}

Retuned retuned(const std::vector<uint8_t>& mask, int root, const TuningShape& from, const TuningShape& to) {
    const int Nsrc = (int)from.offsets.size(), Ndst = (int)to.offsets.size();
    if (!from.rootMovesTuning && !to.rootMovesTuning) return retuned(mask, root, Nsrc, Ndst);
    // Each degree's interval above the root, in cents: an unequal tuning's own notes, which Root moves, or the
    // steps from the root
    const int r = wrapStep(root, from.rootMovesTuning ? 12 : Nsrc);
    auto interval = [&](int degree) {
        if (from.rootMovesTuning) return from.offsets[(size_t)degree];
        const int step = r + degree;
        return (step < Nsrc ? from.offsets[(size_t)step] : from.offsets[(size_t)(step - Nsrc)] + from.periodCents) - from.offsets[(size_t)r];
    };
    // The root's position in the period: a step's pitch over the period, and an unequal tuning's root, one of
    // the 12 notes, r/12, both ways, so it keeps its name between unequal tunings whatever their periods
    Retuned out;
    const double rootPosition = from.rootMovesTuning ? (double)r / 12.0 : from.offsets[(size_t)r] / from.periodCents;
    out.root = wrapStep(roundHalfUp(rootPosition * (to.rootMovesTuning ? 12.0 : (double)Ndst)), to.rootMovesTuning ? 12 : Ndst);
    const std::vector<uint8_t> src = current(mask, Nsrc);
    if (std::find(src.begin(), src.end(), 0) == src.end()) {   // every note plays
        out.mask = full(Ndst);
        return out;
    }
    out.mask.assign((size_t)Ndst, 0);
    // Each note keeps its interval above the root, as a share of the period, whatever the root's rounding
    for (int i = 0; i < Nsrc; ++i) if (src[(size_t)i]) {
        const double share = interval(i) / from.periodCents;
        const int entry = to.rootMovesTuning ? nearestEntry(to, share * to.periodCents)
                                             : wrapStep(roundHalfUp(share * (double)Ndst), Ndst);
        out.mask[(size_t)entry] = 1;
    }
    return out;
}
} // namespace mask

namespace scale {
bool masksEqual(const std::vector<uint8_t>& mask1, const std::vector<uint8_t>& mask2) {
    if (mask1.size() != mask2.size()) return false;
    if (mask1.empty()) return true;
    const int N = (int)mask1.size();
    // Each mask rotated so its first note is at position 0
    auto normalizeMask = [N](const std::vector<uint8_t>& mask) {
        int rootOffset = 0;
        for (int i = 0; i < N; ++i) if (mask[(size_t)i] != 0) { rootOffset = i; break; }
        std::vector<uint8_t> normalized((size_t)N, 0);
        for (int i = 0; i < N; ++i) normalized[(size_t)i] = mask[(size_t)((i + rootOffset) % N)];
        return normalized;
    };
    return normalizeMask(mask1) == normalizeMask(mask2);
}

const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, const Scale* scales, int numScales, int scaleIndex) {
    if (customMask.empty() || !scales || numScales <= 0) return nullptr;
    if (scaleIndex >= 0 && scaleIndex < numScales && masksEqual(customMask, scales[scaleIndex].mask))
        return &scales[scaleIndex];
    for (int i = 0; i < numScales; ++i)
        if (masksEqual(customMask, scales[i].mask)) return &scales[i];
    return nullptr;
}

const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, int edo, int scaleIndex) {
    return detectMatchingScale(customMask, scalesEDO(edo), numScalesEDO(edo), scaleIndex);
}

PresetScales presetScales(int tuningMode, int edo, int nonOctaveSteps, float nonOctavePeriodOct, const hi::dsp::UnequalTuning& unequal) {
    PresetScales p;
    int steps = 0;
    if (tuningMode == hi::dsp::kTuningEdo) {
        steps = edo;
        p.label = std::to_string(edo) + "-EDO Chords & Scales";
    } else if (tuningMode == hi::dsp::kTuningNonOctave) {
        steps = nonOctaveSteps;
        const NonOctavePreset* preset = findNonOctavePreset(nonOctaveSteps, nonOctavePeriodOct);
        p.label = preset ? preset->scaleGroup : "Experimental";
    } else {
        if (unequal.offsets.size() != 12 || std::fabs(unequal.periodCents - 1200.0) >= hi::dsp::kMinNoteGapCents) return p;
        steps = 12;
        p.label = "12-note Chords & Scales";
    }
    p.scales = scalesEDO(steps);
    p.count = numScalesEDO(steps);
    return p;
}
} // namespace scale

}} // namespace hi::music
