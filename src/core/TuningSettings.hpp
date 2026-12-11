#pragma once
// TuningSettings: a module's tuning, root and scale as plain data, which TuningModel keeps and SettingsJson saves.
// Jansson-free, so the JSON and the engine depend only on plain data.
#include "TuningPresets.hpp"
#include "TuningTable.hpp"
#include <cstdint>
#include <vector>

namespace hi { namespace dsp {

// The tuning, root and scale, with the patch key each is saved under.
struct TuningSettings {
    int   tuningMode = kTuningEdo;                                         // "tuningMode", a TuningMode
    int   edo = 12;                                                        // "edo"
    int   nonOctaveSteps = hi::music::defaultNonOctavePreset().steps;      // "nonOctaveSteps"
    float nonOctavePeriodOct = hi::music::defaultNonOctavePreset().periodOct; // "nonOctavePeriodOct", in octaves
    UnequalTuning unequal;          // "unequalNotes", "unequalPeriodCents" and "unequalName": the unequal tuning
                                    // kTuningUnequal plays, built in or imported, saved only while it plays
    // A step, 0 to N-1, in EDO and non-octave tunings (in 12-EDO 0 = C), and one of the 12 notes, 0 = C to 11 = B,
    // in an unequal tuning, which it moves (Root moves unequal tunings in docs/design.md)
    int   rootNote = 0;                                                    // "rootNote"
    std::vector<uint8_t> mask;      // "customMaskGeneric", saved once set: the scale, root-relative, one entry per step
    int   scaleIndex = 0;           // "scaleIndex": the preset last picked, which names the scale when two hold it
};
// Whether two settings hold the same tuning, root and scale, every field alike.
inline bool operator==(const TuningSettings& a, const TuningSettings& b) {
    return a.tuningMode == b.tuningMode && a.edo == b.edo && a.nonOctaveSteps == b.nonOctaveSteps &&
           a.nonOctavePeriodOct == b.nonOctavePeriodOct && a.unequal == b.unequal && a.rootNote == b.rootNote &&
           a.mask == b.mask && a.scaleIndex == b.scaleIndex;
}
inline bool operator!=(const TuningSettings& a, const TuningSettings& b) { return !(a == b); }

// The table the settings play.
inline TuningTable tableForSettings(const TuningSettings& t) {
    return tableForSettings(t.tuningMode, t.edo, t.nonOctaveSteps, t.nonOctavePeriodOct, t.unequal, t.rootNote, t.mask);
}

}} // namespace hi::dsp
