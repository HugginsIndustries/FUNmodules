#pragma once
// The built-in tunings the core tests and the module harness name. A name with no tuning is a typo in a test,
// so each lookup says which name and stops, rather than crashing on nothing or checking against another tuning.
#include "../src/core/TuningPresets.hpp"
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

} // namespace pqtests
