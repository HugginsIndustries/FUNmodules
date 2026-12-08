// The patches module_check saves and loads and patch_golden records: each tuning setup saved in each of kRuns runs,
// with every other setting away from its default in some run, and any two settings of one JSON type differing in
// some run of each setup, so a key swapped with another, in saving and loading alike, shows.
#pragma once
#include "harness_common.hpp"
#include "../TuningLookups.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#ifndef PQ_SCALA_FILES
#error "PQ_SCALA_FILES must name the folder of the .scl files in tests/scala"
#endif

namespace patchsaves {

// Every switch, and every setting with two or three values, has a fixed code of its own, and in run r takes its first
// value when bit r of its code is set and its second when not. Codes run from 1 to 2^kRuns - 2, so each has a set and
// a clear bit and takes both values, and no two are the same, so any two such settings differ in a run. A code
// belongs to its setting, so removing or moving a setting leaves every other's values, and the golden's, as they were.
const int kRuns = 8;

// Every setting outside the tuning, for run `run`: the switches and the settings of two or three values by their
// codes, and every other number its own value, away from its default and from every other setting's and each
// setup's tuning settings.
inline void setEverySetting(PolyQuanta& m, int run) {
    std::vector<bool> used((size_t)1 << kRuns, false);
    auto on = [run, &used](int code) {
        if (code < 1 || code > (1 << kRuns) - 2 || used[(size_t)code]) {
            std::fprintf(stderr, "Code %d is used twice or outside 1 to %d\n", code, (1 << kRuns) - 2);
            std::abort();
        }
        used[(size_t)code] = true;
        return ((code >> run) & 1) != 0;
    };
    m.forcedChannels = 7;
    m.sumToMonoOut = on(1); m.avgWhenSumming = on(2); m.pitchSafeGlide = on(3); m.softClipOut = on(4);
    m.clipVppIndex = 4;
    m.rangeMode = on(5) ? 1 : 0;
    m.snapOffsetMode = on(6) ? 2 : 1;
    m.gSlew.mode = on(7); m.gSlew.a = 0.25f; m.gSlew.b = 0.875f;
    m.gOffset.mode = on(8); m.gOffset.a = -1.5f; m.gOffset.b = 2.25f;
    m.attenuverterAlwaysOn = on(9); m.slewAddAlwaysOn = on(10); m.globalOffsetAlwaysOn = on(11); m.rangeOffsetAlwaysOn = on(12);
    m.strumEnabled = on(13); m.strumMode = on(14) ? 2 : 1; m.strumType = on(15) ? 1 : 0; m.strumMs = 0.125f;
    m.randSlew = on(16); m.randOffset = on(17); m.randShapes = on(18); m.randMaxPct = 0.375f;
    m.rndAutoEnabled = on(19); m.rndSyncMode = on(20); m.rndTimeRawFree = 0.3125f; m.rndTimeRawSync = 0.6875f;
    m.quantStrength = 0.71875f; m.quantRoundMode = 3; m.stickinessCents = 7.5f; m.scaleIndex = 8;
    m.lockRiseShape = on(21); m.lockFallShape = on(22); m.allowRiseShape = on(23); m.allowFallShape = on(24);
    m.polyFadeSec = 0.1875f;
    m.quantizerPos = on(25) ? 1 : 0;
    for (int i = 0; i < 16; ++i) {
        const int c = 26 + 8 * i;     // the channel's eight codes
        m.snapOffsetModeCh[i] = on(c) ? 2 : 1;
        m.qzEnabled[i] = on(c + 1);
        m.slewEnabled[i] = on(c + 2);
        m.lockSlew[i] = on(c + 3);
        m.lockOffset[i] = on(c + 4);
        m.allowSlew[i] = on(c + 5);
        m.allowOffset[i] = on(c + 6);
        m.periodShift[i] = (on(c + 7) ? -1 : 1) * (1 + i % 5);
        m.preScale[i] = 2.f + 0.25f * (float)i;
        m.preOffset[i] = -1.f - 0.5f * (float)i;
    }
}

// A tuning setup, named for the failed checks and the golden.
struct Setup {
    const char* name;
    void (*setUp)(PolyQuanta&);
};

// One of each kind of tuning, and an EDO without a scale, each on a root no other setting's value matches.
inline std::vector<Setup> tuningSetups() {
    return {
        {"19-EDO", [](PolyQuanta& m) {
            m.tuningMode = hi::dsp::kTuningEdo; m.edo = 19; m.rootNote = 5;
            m.customMaskGeneric = maskFrom(19, {0, 3, 6, 8, 11, 14, 17});
        }},
        {"Bohlen-Pierce", [](PolyQuanta& m) {     // a period other than the default preset's
            m.tuningMode = hi::dsp::kTuningNonOctave; m.nonOctaveSteps = 13;
            m.nonOctavePeriodOct = pqtests::nonOctavePreset("Bohlen-Pierce").periodOct;
            m.rootNote = 10;
            m.customMaskGeneric = maskFrom(13, {0, 2, 3, 5, 6, 8, 9, 11, 12});
        }},
        {"Vallotti", [](PolyQuanta& m) {
            m.changeToUnequal(pqtests::builtIn("Vallotti"));
            m.rootNote = 11;
            m.customMaskGeneric = maskFrom(12, {0, 2, 3, 5, 7, 8, 10});
        }},
        {"unequal just tritave", [](PolyQuanta& m) {
            m.tuningMode = hi::dsp::kTuningUnequal; m.rootNote = 6;
            m.unequalTuning = pqtests::justTritave();
            m.customMaskGeneric = maskFrom(9, {0, 2, 3, 5, 7, 8});
        }},
        {"Latin-1 import", [](PolyQuanta& m) {     // a description that isn't UTF-8 in the file
            const std::string failure = m.importScala(std::string(PQ_SCALA_FILES) + "/latin1-description.scl");
            if (!failure.empty()) {
                std::fprintf(stderr, "The Latin-1 setup's import failed: %s\n", failure.c_str());
                std::abort();
            }
            m.rootNote = 10;
            m.customMaskGeneric = maskFrom(2, {0, 1});
        }},
        {"12-EDO without a scale", [](PolyQuanta& m) {     // a new module's tuning, whose patch has no customMaskGeneric
            m.rootNote = 11;
        }},
    };
}

// The module `setup` makes, with every other setting as run `run` sets it and its table published.
inline PolyQuanta* savedModule(const Setup& setup, int run) {
    PolyQuanta* m = new PolyQuanta();
    setup.setUp(*m);
    setEverySetting(*m, run);
    m->scaleChanged();
    return m;
}

// `m`'s patch, written as Rack writes it and read back: a new reference.
inline json_t* savedPatch(PolyQuanta& m) {
    json_t* patch = m.dataToJson();
    char* text = json_dumps(patch, JSON_INDENT(2));      // as rack::patch::Manager::saveAutosave writes it
    json_decref(patch);
    json_error_t error;
    json_t* reread = json_loads(text, 0, &error);
    std::free(text);
    return reread;
}

// A JSON value as compact patch text, or "nothing".
inline std::string jsonText(const json_t* value) {
    if (!value) return "nothing";
    char* text = json_dumps(value, JSON_ENCODE_ANY | JSON_COMPACT);
    const std::string out = text ? text : "?";
    std::free(text);
    return out;
}

} // namespace patchsaves
