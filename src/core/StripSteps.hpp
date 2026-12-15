#pragma once
// StripSteps: what the global strip's TUNING, ROOT and SCALE arrows step to from the tuning, root and scale playing,
// each a row of its box's menu, so a click does what picking that row does, each list wraps at its ends, and whether
// there's anything to step to (Strip arrows in docs/design.md). The Tuning menu's rows play and tick their tunings
// through the same stops. Rack's Randomize picks the tuning, the root and the scale from the same lists (Rack's
// Randomize on PolyQuanta). UI thread only, as the tuning model's writers are. Rack-free, so the core tests test every
// list.
#include "MosScales.hpp"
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

// A scale SCALE's arrows stop at, a row of the Scale menu: one of the tuning's named scales, or a mode of one of its MOS
// scales that is no named scale (Strip arrows in docs/design.md).
struct ScaleStop {
    int preset = -1;          // the named scale, as its index in the tuning's presetScales(), or -1 for a MOS mode
    mos::MosScale scale;      // a MOS mode's scale, as "MOS scales ▸" lists it
    mos::Mode mode;           // a MOS mode
};

// Every stop of `tuning`, in the Scale menu's order: its named scales, then the modes of its MOS scales (mosScales),
// by size, then generator, then mode, brightest first, but those that are named scales, which the arrows reach as
// those, so each scale comes once and the SCALE box shows a MOS stop by its MOS label.
std::vector<ScaleStop> scaleStops(const hi::dsp::TuningModel& tuning);

// The stop playing, as its index in `stops`, the tuning's scaleStops(): the named scale playing, or the MOS mode, or -1
// for any other scale, such as a custom scale that is no MOS, or a MOS the menu doesn't offer.
int scaleStopOf(const hi::dsp::TuningModel& tuning, const std::vector<ScaleStop>& stops);

// The stop SCALE's ▶ (`direction` 1) or ◀ (-1) goes to, as its index in `stops`, the tuning's scaleStops(), wrapping,
// or -1 when there's none. From a scale that is no stop it steps from the named scale last picked, scaleIndex.
int stepScaleStop(const hi::dsp::TuningModel& tuning, const std::vector<ScaleStop>& stops, int direction);

// Plays `stop` on `tuning`, as its row in the Scale menu does: a named scale's pick, or a MOS mode written from the
// root.
void playScaleStop(hi::dsp::TuningModel& tuning, const ScaleStop& stop);

// Whether SCALE's arrows have a stop to go to other than the scale playing, the same each way: not in a tuning with no
// stop, nor in one whose one stop plays, where they're greyed. Read every frame, so it counts the named scales and the
// cached MOS scales rather than listing the stops: two named scales are two stops, and each MOS scale has at least 4
// modes, of which a tuning's one named scale can be at most one, so a MOS scale always leaves stops to go to.
bool hasOtherScaleStop(const hi::dsp::TuningModel& tuning);

// Rack's Randomize's picks for the strip, each drawn from `uniform`: a random stop of tuningStops(), played as its row
// plays it, then a random root of that tuning's rootCount(), then a random preset scale of it, if it has any (Rack's
// Randomize on PolyQuanta in docs/design.md).
void randomizeStrip(hi::dsp::TuningModel& tuning, hi::dsp::Uniform uniform);

}} // namespace hi::music
