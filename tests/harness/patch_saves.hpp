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
    hi::dsp::OutputSettings& out = m.settings.output;
    out.forcedChannels = 7;
    out.softClip = on(4);
    out.rangeVppIndex = 4;
    out.rangeMode = on(5) ? 1 : 0;
    hi::dsp::GlobalKnobSettings& g = m.settings.globals;
    g.slew.mode = on(7); g.slew.a = 0.25f; g.slew.b = 0.875f;
    g.offset.mode = on(8); g.offset.a = -1.5f; g.offset.b = 2.25f;
    g.attenuverterAlwaysOn = on(9); g.slewAddAlwaysOn = on(10); g.globalOffsetAlwaysOn = on(11); g.rangeOffsetAlwaysOn = on(12);
    hi::dsp::StrumSettings& strum = m.settings.strum;
    strum.enabled = on(13); strum.direction = on(14) ? 2 : 1; strum.spreadMs = 0.125f;
    hi::dsp::RandomizeTiming& r = m.settings.randomizeTiming;
    r.autoOn = on(19); r.sync = on(20); r.timeFree = 0.3125f; r.timeSync = 0.6875f;
    hi::dsp::QuantizerSettings& q = m.settings.quantizer;
    q.strength = 0.71875f; q.roundMode = 3; q.stickinessCents = 7.5f;
    setTuning(m, [](hi::dsp::TuningSettings& t) { t.scaleIndex = 8; });
    // Each knob's Randomize section: each tick its own code, and its numbers sixty-fourths and their halves no other
    // field of its kind holds, with every range in order and within its travel
    hi::dsp::KnobRandomizeSettings& k = m.knobRandomize;
    hi::dsp::KnobRandomize& rise = k.shapes[hi::dsp::kRiseShape];
    hi::dsp::KnobRandomize& fall = k.shapes[hi::dsp::kFallShape];
    rise.on = on(21); rise.amount = 0.359375f; rise.chance = 0.640625f; rise.min = -0.828125f; rise.max = 0.296875f;
    fall.on = on(22); fall.amount = 0.453125f; fall.chance = 0.578125f; fall.min = -0.546875f; fall.max = 0.703125f;
    out.fadeSec = 0.1875f;
    q.position = on(25) ? 1 : 0;
    for (int i = 0; i < hi::dsp::kChannelCount; ++i) {
        const int c = 26 + 8 * i;     // the channel's eight codes, of which c + 1, c + 5 and c + 6 are free
        hi::dsp::ChannelSettings& ch = m.settings.channels[i];
        ch.slew = on(c + 2);
        hi::dsp::KnobRandomize& slew = k.slews[i];
        hi::dsp::KnobRandomize& offset = k.offsets[i];
        slew.on = on(c + 3);
        offset.on = on(c + 4);
        slew.amount = 0.53125f + 0.015625f * (float)i;
        slew.chance = 0.265625f + 0.015625f * (float)i;
        slew.min = 0.0390625f + 0.0078125f * (float)i;
        slew.max = 0.8046875f - 0.0078125f * (float)i;
        offset.amount = 0.4140625f + 0.0234375f * (float)i;
        offset.chance = 0.1484375f + 0.03125f * (float)i;
        offset.min = -1.5625f + 0.0625f * (float)i;               // in periods of the tuning
        offset.max = 0.8125f + 0.046875f * (float)i;
        ch.periodShift = (on(c + 7) ? -1 : 1) * (1 + i % 5);
        ch.preScale = 2.f + 0.25f * (float)i;
        ch.detuneCents = (on(c) ? -1.f : 1.f) * (3.5f + 6.25f * (float)i);
        // The quantize strength: odd sixty-fourths, which no other setting holds
        ch.quantizeStrength = 0.046875f + 0.0625f * (float)i;
        // The vibrato: each channel's On has its own code after the channels' eight, and its numbers are eighths,
        // quarters and odd sixteenths no other setting holds
        ch.vibrato.on = on(154 + i);
        ch.vibrato.rateHz = 6.125f + 0.5f * (float)i;
        ch.vibrato.depthCents = 37.5f + 1.25f * (float)i;
        ch.vibrato.delaySec = 0.03125f + 0.125f * (float)i;
        // The slew options: each channel's two have their own codes after the vibrato's
        ch.everyNote = on(170 + i);
        ch.constantTime = on(186 + i);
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
            setTuning(m, [](hi::dsp::TuningSettings& t) {
                t.tuningMode = hi::dsp::kTuningEdo; t.edo = 19; t.rootNote = 5;
                t.mask = maskFrom(19, {0, 3, 6, 8, 11, 14, 17});
            });
        }},
        {"Bohlen-Pierce", [](PolyQuanta& m) {     // a period other than the default preset's
            setTuning(m, [](hi::dsp::TuningSettings& t) {
                t.tuningMode = hi::dsp::kTuningNonOctave; t.nonOctaveSteps = 13;
                t.nonOctavePeriodOct = pqtests::nonOctavePreset("Bohlen-Pierce").periodOct;
                t.rootNote = 10;
                t.mask = maskFrom(13, {0, 2, 3, 5, 6, 8, 9, 11, 12});
            });
        }},
        {"Vallotti", [](PolyQuanta& m) {
            m.tuning.changeToUnequal(pqtests::builtIn("Vallotti"));
            m.tuning.setRoot(11);
            m.tuning.setScaleMask(maskFrom(12, {0, 2, 3, 5, 7, 8, 10}));
        }},
        {"unequal just tritave", [](PolyQuanta& m) {
            setTuning(m, [](hi::dsp::TuningSettings& t) {
                t.tuningMode = hi::dsp::kTuningUnequal; t.rootNote = 6;
                t.unequal = pqtests::justTritave();
                t.mask = maskFrom(9, {0, 2, 3, 5, 7, 8});
            });
        }},
        {"Latin-1 import", [](PolyQuanta& m) {     // a description that isn't UTF-8 in the file
            const std::string failure = m.importScala(std::string(PQ_SCALA_FILES) + "/latin1-description.scl");
            if (!failure.empty()) {
                std::fprintf(stderr, "The Latin-1 setup's import failed: %s\n", failure.c_str());
                std::abort();
            }
            m.tuning.setRoot(10);
            m.tuning.setScaleMask(maskFrom(2, {0, 1}));
        }},
        {"12-EDO without a scale", [](PolyQuanta& m) {     // a new module's tuning, whose patch has no customMaskGeneric
            m.tuning.setRoot(11);
        }},
    };
}

// The module `setup` makes, with every other setting as run `run` sets it, and the table its tuning writers published.
inline PolyQuanta* savedModule(const Setup& setup, int run) {
    PolyQuanta* m = new PolyQuanta();
    setup.setUp(*m);
    setEverySetting(*m, run);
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
