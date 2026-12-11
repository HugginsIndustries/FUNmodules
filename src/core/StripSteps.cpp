#include "StripSteps.hpp"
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

int stepScale(const hi::dsp::TuningModel& tuning, int direction) {
    const scale::PresetScales presets = tuning.presetScales();
    if (!presets.scales || presets.count <= 0) return -1;
    const Scale* playing = tuning.playingPreset();
    const int from = playing ? (int)(playing - presets.scales) : std::max(0, std::min(tuning.settings().scaleIndex, presets.count - 1));
    return wrapped(from + direction, presets.count);
}

bool canStepScale(const hi::dsp::TuningModel& tuning, int direction) {
    const int index = stepScale(tuning, direction);
    return index >= 0 && tuning.playingPreset() != &tuning.presetScales().scales[index];
}

void randomizeStrip(hi::dsp::TuningModel& tuning, hi::dsp::Uniform uniform) {
    const std::vector<TuningStop>& stops = tuningStops();
    playTuningStop(tuning, stops[(size_t)randomIndex(uniform, (int)stops.size())]);
    tuning.setRoot(randomIndex(uniform, rootCount(tuning)));
    const scale::PresetScales presets = tuning.presetScales();
    if (presets.scales && presets.count > 0) tuning.pickPreset(randomIndex(uniform, presets.count));
}

}} // namespace hi::music
