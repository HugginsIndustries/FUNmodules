#pragma once
// TuningPresets: PolyQuanta's built-in tunings other than EDOs, in the order its Tuning menu lists them (One
// Tuning menu in docs/design.md): the non-octave presets, equal steps of a period other than the octave, and
// the just-intonation and historical tunings, unequal tunings of listed notes. Patches save a non-octave
// tuning as its step count and period, and an unequal tuning as its notes, period and name, never as its
// place in these lists. Each value's published source is cited where it is defined, in TuningPresets.cpp.
#include "TuningTable.hpp"
#include <string>
#include <vector>

namespace hi { namespace music {

// A non-octave preset: `steps` equal steps per period of `periodOct` octaves, whose preset scales the Scale
// menu lists under `scaleGroup`.
struct NonOctavePreset {
    const char* name;
    int steps;
    float periodOct;
    const char* scaleGroup;
};
const std::vector<NonOctavePreset>& nonOctavePresets();
// The preset a non-octave tuning plays until one is picked, and when a patch leaves it unset: Carlos Alpha,
// the first.
const NonOctavePreset& defaultNonOctavePreset();
// The preset a non-octave tuning of `steps` steps per period of `periodOct` octaves is, or nullptr.
const NonOctavePreset* findNonOctavePreset(int steps, float periodOct);

// The built-in unequal tunings, each its notes from 1/1 in cents, its period and its name: the Tuning menu's
// Just intonation group, and its Historical temperaments group.
const std::vector<hi::dsp::UnequalTuning>& justIntonationPresets();
const std::vector<hi::dsp::UnequalTuning>& historicalPresets();
// Every built-in unequal tuning, Just intonation's then Historical temperaments'.
const std::vector<const hi::dsp::UnequalTuning*>& unequalPresets();
// The built-in unequal tuning that `tuning` is: its name, and its notes and period within a millionth of a
// cent, so a patch saved where the maths library rounds a last bit differently still names it. Or nullptr.
const hi::dsp::UnequalTuning* findUnequalPreset(const hi::dsp::UnequalTuning& tuning);
// The built-in unequal tuning named `name`, or nullptr.
const hi::dsp::UnequalTuning* findUnequalPreset(const std::string& name);

}} // namespace hi::music
