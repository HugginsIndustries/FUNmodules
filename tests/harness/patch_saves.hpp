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

// Every setting outside the tuning, for run `run`: the switches and the settings of two or three values by their codes,
// every other number its own value, away from its default and from every other setting's and each setup's tuning
// settings, the reference pitch, the channels' names and color picks, the preset picked, the panel's theme, the global
// display colors and the readouts' units.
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
    hi::dsp::StrumSettings& strum = m.settings.strum;
    strum.enabled = on(13); strum.direction = on(14) ? 2 : 1; strum.spreadMs = 0.125f;
    hi::dsp::QuantizerSettings& q = m.settings.quantizer;
    q.roundMode = 3; q.stickinessCents = 7.5f;
    setTuning(m, [](hi::dsp::TuningSettings& t) { t.scaleIndex = 8; });
    // The reference pitch, on a note and at a frequency no other setting's value matches: E4 = 329.625 Hz, exact in
    // binary (Reference pitch)
    hi::dsp::ReferencePitch reference;
    reference.note = 4; reference.hz = 329.625;
    m.tuning.setReference(reference);
    out.fadeSec = 0.1875f;
    out.spreading = on(15);
    q.position = on(25) ? 1 : 0;
    for (int i = 0; i < PolyQuanta::kChannels; ++i) {
        // The slew options: each channel's four have codes of their own, Every note's from 170 and 202 on and Constant
        // time's from 186 and 218 on
        hi::dsp::ChannelSettings& ch = m.settings.channels[i];
        ch.everyNote[hi::dsp::kRise] = on(170 + i);
        ch.constantTime[hi::dsp::kRise] = on(186 + i);
        ch.everyNote[hi::dsp::kFall] = on(202 + i);
        ch.constantTime[hi::dsp::kFall] = on(218 + i);
        ch.changeGateSec = 0.28125f + 0.015625f * (float)i;     // 281.25 ms to 390.625 ms, exact in binary
        // DEPTH's Depth in steps from 234 on, and Steps stay in scale from 242 on
        ch.depthInSteps = on(234 + i);
        ch.stepsInScale = on(242 + i);
    }
    // The channels' names, each different in every channel and run, and from every tuning's name
    for (int c = 0; c < PolyQuanta::kChannels; ++c) m.names.names[c] = "R" + std::to_string(run + 1) + " CH" + std::to_string(c + 1);
    // The channels' colors, each of the eight by three codes of its own, from 30, 38 and 72 on, or Match global by a
    // fourth, from 80 on, so any two channels differ in some run (Lit displays)
    hi::ui::DisplayColors& colors = m.displayColors;
    auto litColor = [](bool first, bool second, bool third) {
        return hi::ui::pickOf(hi::ui::kLitColors[(first ? 4 : 0) + (second ? 2 : 0) + (third ? 1 : 0)]);
    };
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        const hi::ui::ColorPick color = litColor(on(30 + c), on(38 + c), on(72 + c));
        colors.colors[c] = on(80 + c) ? hi::ui::ColorPick::MatchGlobal : color;
    }
    // The channels' CV colors the same way, from 48, 56 and 88 on, or Match channel by a fourth code, from 64 on, or
    // Match global by a fifth, from 96 on
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        const hi::ui::ColorPick cv = litColor(on(48 + c), on(56 + c), on(88 + c));
        const bool matchChannel = on(64 + c);
        colors.cvColors[c] = on(96 + c) ? hi::ui::ColorPick::MatchGlobal : matchChannel ? hi::ui::ColorPick::MatchChannel : cv;
    }
    // The preset picked, a user's or, in a subfolder, a factory one by its code, each with its own file and state
    const bool factory = on(26);
    m.preset.folder = factory ? hi::dsp::kFactoryPresets : hi::dsp::kUserPresets;
    m.preset.file = std::string(factory ? "02_Group/" : "") + "R" + std::to_string(run + 1) + " preset.vcvm";
    m.preset.fingerprint = 0x0123456789abcdefULL + (uint64_t)run;
    // The panel's theme, each part away from Default: its mode Auto, Dark or Light by two codes of its own, and its
    // theme each of the eight colors' by three more (Panel theme), by its id, which a patch saves whether or not a
    // theme of that id is read
    const char* const themes[] = {"white", "red", "orange", "yellow", "green", "blue", "indigo", "violet"};
    const bool picked = on(27), dark = on(28);
    m.panelTheme.mode = !picked ? hi::ui::ThemeMode::Auto : dark ? hi::ui::ThemeMode::Dark : hi::ui::ThemeMode::Light;
    m.panelTheme.id = themes[(on(117) ? 4 : 0) + (on(118) ? 2 : 0) + (on(119) ? 1 : 0)];
    // The global display colors: the display color by three codes of its own, or Match theme by a fourth, "Channels ▸"
    // by three more, or Rainbow or Match global by a fourth and a fifth, and "CV ▸" the same, or Match channel or Reverse
    const hi::ui::ColorPick display = litColor(on(46), on(47), on(104));
    colors.global.display = on(120) ? hi::ui::ColorPick::MatchTheme : display;
    const hi::ui::ColorPick channels = litColor(on(105), on(106), on(107));
    const bool rainbow = on(108);
    colors.global.channels = on(109) ? hi::ui::ColorPick::MatchGlobal : rainbow ? hi::ui::ColorPick::Rainbow : channels;
    const hi::ui::ColorPick cv = litColor(on(110), on(111), on(112));
    const bool matchChannel = on(113);
    colors.global.cv = on(114) ? hi::ui::ColorPick::Reverse : matchChannel ? hi::ui::ColorPick::MatchChannel : cv;
    // The readouts' units, each of the four by two codes of their own (Output units)
    const bool cents = on(115), fromA4 = on(116);
    m.outputUnits = cents ? (fromA4 ? hi::ui::OutputUnits::CentsFromA4 : hi::ui::OutputUnits::CentsFromC4)
                          : (fromA4 ? hi::ui::OutputUnits::CentsFromReference : hi::ui::OutputUnits::Hertz);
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
