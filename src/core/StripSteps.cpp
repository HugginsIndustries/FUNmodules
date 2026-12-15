#include "StripSteps.hpp"
#include "ScaleMask.hpp"
#include <algorithm>

namespace hi { namespace music {

// `i` brought into 0 to n-1, so a step past either end comes in at the other.
static int wrapped(int i, int n) { return ((i % n) + n) % n; }

// A random index from 0 to n-1, drawn from `uniform`.
static int randomIndex(hi::dsp::Uniform uniform, int n) { return std::min((int)(uniform() * (float)n), n - 1); }

const std::vector<TuningStop>& tuningStops() {
    static const std::vector<TuningStop> v = [] {
        std::vector<TuningStop> stops;
        for (const EdoQuickPick& q : edoQuickPicks()) {
            TuningStop s;
            s.edo = q.edo;
            s.quickPick = &q;
            stops.push_back(s);
        }
        for (const NonOctavePreset& p : nonOctavePresets()) {
            TuningStop s;
            s.mode = hi::dsp::kTuningNonOctave;
            s.nonOctave = &p;
            stops.push_back(s);
        }
        for (const hi::dsp::UnequalTuning* u : unequalPresets()) {
            TuningStop s;
            s.mode = hi::dsp::kTuningUnequal;
            s.unequal = u;
            stops.push_back(s);
        }
        return stops;
    }();
    return v;
}

int tuningStopOf(const hi::dsp::TuningSettings& t) {
    const std::vector<TuningStop>& stops = tuningStops();
    const NonOctavePreset* nonOctave = t.tuningMode == hi::dsp::kTuningNonOctave ? findNonOctavePreset(t.nonOctaveSteps, t.nonOctavePeriodOct) : nullptr;
    const hi::dsp::UnequalTuning* unequal = t.tuningMode == hi::dsp::kTuningUnequal ? findUnequalPreset(t.unequal) : nullptr;
    for (size_t i = 0; i < stops.size(); ++i) {
        const TuningStop& s = stops[i];
        if (s.mode != t.tuningMode) continue;
        if ((s.mode == hi::dsp::kTuningEdo && s.edo == t.edo) ||
            (s.mode == hi::dsp::kTuningNonOctave && nonOctave && s.nonOctave == nonOctave) ||
            (s.mode == hi::dsp::kTuningUnequal && unequal && s.unequal == unequal))
            return (int)i;
    }
    return -1;
}

const TuningStop& stepTuning(const hi::dsp::TuningSettings& t, int direction) {
    const std::vector<TuningStop>& stops = tuningStops();
    const int n = (int)stops.size();
    const int at = tuningStopOf(t);
    if (at >= 0) return stops[(size_t)wrapped(at + direction, n)];
    if (t.tuningMode == hi::dsp::kTuningEdo) {
        // The quick picks come first, in order of EDO: ▶ goes to the first above, or past the last to the stop after
        // it, and ◀ to the last below, or past the first to the last stop
        const int picks = (int)edoQuickPicks().size();
        if (direction > 0) {
            for (int i = 0; i < picks; ++i) if (stops[(size_t)i].edo > t.edo) return stops[(size_t)i];
            return stops[(size_t)wrapped(picks, n)];
        }
        for (int i = picks - 1; i >= 0; --i) if (stops[(size_t)i].edo < t.edo) return stops[(size_t)i];
        return stops.back();
    }
    return direction > 0 ? stops.front() : stops.back();
}

void playTuningStop(hi::dsp::TuningModel& tuning, const TuningStop& stop) {
    switch (stop.mode) {
        case hi::dsp::kTuningNonOctave:
            tuning.changeTuning(hi::dsp::kTuningNonOctave, stop.nonOctave->steps, stop.nonOctave->periodOct);
            break;
        case hi::dsp::kTuningUnequal: tuning.changeToUnequal(*stop.unequal); break;
        default: tuning.changeTuning(hi::dsp::kTuningEdo, stop.edo, 1.f); break;
    }
}

int rootCount(const hi::dsp::TuningModel& tuning) {
    return tuning.settings().tuningMode == hi::dsp::kTuningUnequal ? 12 : tuning.scaleSteps();
}

int stepRoot(const hi::dsp::TuningModel& tuning, int direction) {
    return wrapped(tuning.settings().rootNote + direction, rootCount(tuning));
}

bool canStepRoot(const hi::dsp::TuningModel& tuning, int direction) {
    return stepRoot(tuning, direction) != tuning.settings().rootNote;
}

// Whether the scale as it plays is MOS stop `stop`'s mode, as "MOS scales ▸" ticks its row.
static bool playsMode(const hi::dsp::TuningModel& tuning, const ScaleStop& stop) {
    const int N = tuning.scaleSteps();
    return mask::current(tuning.settings().mask, N) == mask::fromSteps(stop.mode.notes, N);
}

std::vector<ScaleStop> scaleStops(const hi::dsp::TuningModel& tuning) {
    std::vector<ScaleStop> stops;
    const scale::PresetScales presets = tuning.presetScales();
    const int named = presets.scales ? presets.count : 0;
    for (int i = 0; i < named; ++i) {
        ScaleStop stop;
        stop.preset = i;
        stops.push_back(stop);
    }
    const int N = tuning.scaleSteps();
    for (const mos::MosScale& mosScale : tuning.mosScales()) {
        for (const mos::Mode& mode : mos::modesOf(mosScale, N)) {
            // A mode a named scale matches, as playingPreset matches the scale playing, is that named scale's stop
            if (scale::detectMatchingScale(mask::fromSteps(mode.notes, N), presets.scales, named, -1)) continue;
            ScaleStop stop;
            stop.scale = mosScale;
            stop.mode = mode;
            stops.push_back(stop);
        }
    }
    return stops;
}

int scaleStopOf(const hi::dsp::TuningModel& tuning, const std::vector<ScaleStop>& stops) {
    if (const Scale* playing = tuning.playingPreset()) return (int)(playing - tuning.presetScales().scales);
    for (size_t i = 0; i < stops.size(); ++i)
        if (stops[i].preset < 0 && playsMode(tuning, stops[i])) return (int)i;
    return -1;
}

int stepScaleStop(const hi::dsp::TuningModel& tuning, const std::vector<ScaleStop>& stops, int direction) {
    const int n = (int)stops.size();
    if (n == 0) return -1;
    const int at = scaleStopOf(tuning, stops);
    if (at >= 0) return wrapped(at + direction, n);
    const scale::PresetScales presets = tuning.presetScales();
    if (!presets.scales || presets.count <= 0) return direction > 0 ? 0 : n - 1;
    // The named scales come first, so the one last picked is its own stop
    return wrapped(std::max(0, std::min(tuning.settings().scaleIndex, presets.count - 1)) + direction, n);
}

void playScaleStop(hi::dsp::TuningModel& tuning, const ScaleStop& stop) {
    if (stop.preset >= 0) tuning.pickPreset(stop.preset);
    else tuning.setScaleMask(mask::fromSteps(stop.mode.notes, tuning.scaleSteps()));
}

bool hasOtherScaleStop(const hi::dsp::TuningModel& tuning) {
    const scale::PresetScales presets = tuning.presetScales();
    const int named = presets.scales ? presets.count : 0;
    if (named >= 2 || !tuning.mosScales().empty()) return true;
    return named == 1 && !tuning.playingPreset();
}

void randomizeStrip(hi::dsp::TuningModel& tuning, hi::dsp::Uniform uniform) {
    const std::vector<TuningStop>& stops = tuningStops();
    playTuningStop(tuning, stops[(size_t)randomIndex(uniform, (int)stops.size())]);
    tuning.setRoot(randomIndex(uniform, rootCount(tuning)));
    const scale::PresetScales presets = tuning.presetScales();
    if (presets.scales && presets.count > 0) tuning.pickPreset(randomIndex(uniform, presets.count));
}

}} // namespace hi::music
