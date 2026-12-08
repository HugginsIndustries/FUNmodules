#pragma once
// The built-in tunings the core tests and the module harness name, and the just tritave both build. A name with no
// tuning is a typo in a test, so each lookup says which name and stops, rather than crashing on nothing or checking
// against another tuning.
#include "../src/core/TuningPresets.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace pqtests {

// The built-in unequal tuning named `name`.
inline const hi::dsp::UnequalTuning& builtIn(const std::string& name) {
    if (const hi::dsp::UnequalTuning* t = hi::music::findUnequalPreset(name)) return *t;
    std::fprintf(stderr, "No built-in unequal tuning is named %s\n", name.c_str());
    std::abort();
}

// The non-octave preset named `name`.
inline const hi::music::NonOctavePreset& nonOctavePreset(const std::string& name) {
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets())
        if (name == p.name) return p;
    std::fprintf(stderr, "No non-octave preset is named %s\n", name.c_str());
    std::abort();
}

// A just tuning of the tritave, 3/1, in nine notes, named "Just tritave": an unequal tuning whose period isn't an
// octave.
inline hi::dsp::UnequalTuning justTritave() {
    hi::dsp::UnequalTuning t;
    for (double ratio : {1.0, 25.0 / 21.0, 9.0 / 7.0, 7.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 7.0, 7.0 / 3.0, 25.0 / 9.0})
        t.offsets.push_back(1200.0 * std::log2(ratio));
    t.periodCents = 1200.0 * std::log2(3.0);
    t.name = "Just tritave";
    return t;
}

} // namespace pqtests
