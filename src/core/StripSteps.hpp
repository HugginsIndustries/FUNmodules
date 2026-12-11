#pragma once
// StripSteps: what the global strip's TUNING, ROOT and SCALE arrows step to from the tuning, root and scale playing,
// each a row of its box's menu, so a click does what picking that row does, each list wraps at its ends, and whether
// there's anything to step to (Strip arrows in docs/design.md). The Tuning menu's rows play and tick their tunings
// through the same stops. Rack's Randomize picks the tuning, the root and the scale from the same lists (Rack's
// Randomize on PolyQuanta). UI thread only, as the tuning model's writers are. Rack-free, so the core tests test every
// list.
#include "TuningModel.hpp"
#include "TuningPresets.hpp"
#include "Uniform.hpp"
#include <vector>

namespace hi { namespace music {

// A tuning TUNING's arrows stop at: an EDO quick pick, a non-octave preset, or a built-in unequal tuning.
struct TuningStop {
    int mode = hi::dsp::kTuningEdo;                    // a hi::dsp::TuningMode
    int edo = 12;                                       // kTuningEdo's EDO
    const EdoQuickPick* quickPick = nullptr;            // kTuningEdo's quick pick, with its description
    const NonOctavePreset* nonOctave = nullptr;         // kTuningNonOctave's preset
    const hi::dsp::UnequalTuning* unequal = nullptr;    // kTuningUnequal's built-in tuning
};

// Every stop, in the Tuning menu's order: the EDO quick picks (edoQuickPicks), the non-octave presets, then the
// just-intonation and historical tunings.
const std::vector<TuningStop>& tuningStops();

// The stop the tuning `t` is, as its index in tuningStops(), or -1 for a tuning that is none, such as an EDO that is
// no quick pick, or an imported tuning.
int tuningStopOf(const hi::dsp::TuningSettings& t);

// The stop TUNING's ▶ (`direction` 1) or ◀ (-1) goes to from the tuning `t`, wrapping at the ends. From an EDO that
// is no quick pick, ▶ goes to the next quick pick above it and ◀ to the one below, and from any other tuning that is
// no stop, such as an imported one, ▶ goes to the first stop and ◀ to the last.
const TuningStop& stepTuning(const hi::dsp::TuningSettings& t, int direction);

// Plays `stop` on `tuning`, as its row in the Tuning menu does, carrying the root and the scale over (Scales keep
// their shape across tunings in docs/design.md).
void playTuningStop(hi::dsp::TuningModel& tuning, const TuningStop& stop);

// The roots the Root menu lists for the tuning playing: its steps, or its 12 notes in an unequal tuning.
int rootCount(const hi::dsp::TuningModel& tuning);

// The root ROOT's ▶ (`direction` 1) or ◀ (-1) goes to, wrapping over rootCount().
int stepRoot(const hi::dsp::TuningModel& tuning, int direction);

// Whether ROOT's arrow `direction` goes to another root than the one playing: not in a tuning of one root, such as
// 1-EDO, where it's greyed.
bool canStepRoot(const hi::dsp::TuningModel& tuning, int direction);

// The preset scale, as its index in the tuning's presetScales(), that SCALE's ▶ (`direction` 1) or ◀ (-1) goes to,
// wrapping, or -1 when the tuning has none. From a custom scale it steps from the preset last picked, scaleIndex.
int stepScale(const hi::dsp::TuningModel& tuning, int direction);

// Whether SCALE's arrow `direction` goes to a named scale other than the one playing: not in a tuning with no named
// scale, nor in one whose one named scale plays, where it's greyed. From a custom scale it always does, to a named one.
bool canStepScale(const hi::dsp::TuningModel& tuning, int direction);

// Rack's Randomize's picks for the strip, each drawn from `uniform`: a random stop of tuningStops(), played as its row
// plays it, then a random root of that tuning's rootCount(), then a random preset scale of it, if it has any (Rack's
// Randomize on PolyQuanta in docs/design.md).
void randomizeStrip(hi::dsp::TuningModel& tuning, hi::dsp::Uniform uniform);

}} // namespace hi::music
