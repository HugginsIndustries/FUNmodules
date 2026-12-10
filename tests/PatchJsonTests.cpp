// Round trips of the tuning, the quantizer's settings and the knobs' Randomize sections through patch JSON
// (tuningToJson, tuningFromJson, settingsToJson, settingsFromJson, knobRandomizeToJson and knobRandomizeFromJson in
// SettingsJson), written as Rack writes a patch, with JSON_INDENT(2) and
// Jansson's default 17 significant digits: a generated tuning saves its settings and an unequal tuning its notes,
// period and name, and each loads back exactly. module_check checks every key the module's patch holds.
#include "../src/core/SettingsJson.hpp"
#include "../src/core/TuningPresets.hpp"
#include "TableCompare.hpp"
#include "TuningLookups.hpp"
#include "../src/core/TuningTable.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Patch JSON test failed: %s\n", what.c_str()); ++failures; }
}

// `in` saved to patch text by `save` and loaded by `load` into a default `T`, and the text.
template <typename T>
T roundTrip(const T& in, void (*save)(json_t*, const T&) noexcept, void (*load)(const json_t*, T&) noexcept, std::string* text = nullptr) {
    json_t* saved = json_object();
    save(saved, in);
    char* dumped = json_dumps(saved, JSON_INDENT(2));
    json_decref(saved);
    if (text) *text = dumped;
    json_error_t error;
    json_t* loaded = json_loads(dumped, 0, &error);
    std::free(dumped);
    T out;
    load(loaded, out);
    json_decref(loaded);
    return out;
}

hi::dsp::TuningSettings roundTrip(const hi::dsp::TuningSettings& t, std::string* text = nullptr) {
    return roundTrip(t, &hi::dsp::tuningToJson, &hi::dsp::tuningFromJson, text);
}

bool sameTuning(const hi::dsp::TuningSettings& a, const hi::dsp::TuningSettings& b) {
    bool same = a.edo == b.edo && a.tuningMode == b.tuningMode && a.nonOctaveSteps == b.nonOctaveSteps &&
                a.nonOctavePeriodOct == b.nonOctavePeriodOct && a.mask == b.mask && a.rootNote == b.rootNote &&
                a.scaleIndex == b.scaleIndex;
    if (a.tuningMode == hi::dsp::kTuningUnequal)
        same = same && a.unequal.offsets == b.unequal.offsets && a.unequal.periodCents == b.unequal.periodCents &&
               a.unequal.name == b.unequal.name;
    return same;
}

// The quantizer's settings, and each channel's quantize strength and period shift.
bool sameQuantizer(const hi::dsp::QuantaSettings& a, const hi::dsp::QuantaSettings& b) {
    bool same = a.quantizer.position == b.quantizer.position && a.quantizer.strength == b.quantizer.strength &&
                a.quantizer.roundMode == b.quantizer.roundMode && a.quantizer.stickinessCents == b.quantizer.stickinessCents;
    for (int i = 0; i < 16; ++i)
        same = same && a.channels[i].quantizeStrength == b.channels[i].quantizeStrength &&
               a.channels[i].periodShift == b.channels[i].periodShift;
    return same;
}

using pqtests::sameTable;

// Tuning settings away from every default, so a key that isn't saved or loaded shows: Carlos Beta, not the default
// Carlos Alpha.
hi::dsp::TuningSettings unusual() {
    hi::dsp::TuningSettings t;
    const hi::music::NonOctavePreset& beta = hi::music::nonOctavePresets()[1];
    t.edo = 19; t.nonOctaveSteps = beta.steps; t.nonOctavePeriodOct = beta.periodOct;
    t.scaleIndex = 3;
    return t;
}

// A patch saves and loads its tuning, scale and root exactly: 19-EDO with a scale and root 5, Carlos Beta with
// a scale and root 2, the built-in Pythagorean with Root G, which loads as the same built-in, and an unequal
// just tuning of the tritave, 3/1, with Root D, a scale and a name, whose notes, period and name load bit for
// bit and rebuild the same table.
void testRoundTrips() {
    hi::dsp::TuningSettings edo = unusual();
    edo.tuningMode = hi::dsp::kTuningEdo; edo.rootNote = 5;
    edo.mask = {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0};
    hi::dsp::TuningSettings beta = unusual();
    beta.tuningMode = hi::dsp::kTuningNonOctave; beta.rootNote = 2;
    beta.mask = {1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1};
    hi::dsp::TuningSettings pythagorean = unusual();
    pythagorean.tuningMode = hi::dsp::kTuningUnequal; pythagorean.rootNote = 7;
    pythagorean.unequal = pqtests::builtIn("Pythagorean");
    pythagorean.mask = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    hi::dsp::TuningSettings tritave = unusual();
    tritave.tuningMode = hi::dsp::kTuningUnequal; tritave.rootNote = 2;
    tritave.unequal = pqtests::justTritave();
    tritave.unequal.name = "Just tritave, \"Bohlen-Pierce\" – ü";
    tritave.mask = {1, 0, 1, 1, 0, 1, 0, 1, 1};

    struct Case { const char* name; hi::dsp::TuningSettings tuning; };
    for (const Case& c : {Case{"19-EDO", edo}, Case{"Carlos Beta", beta}, Case{"Pythagorean", pythagorean}, Case{"just tritave", tritave}}) {
        std::string text;
        const hi::dsp::TuningSettings loaded = roundTrip(c.tuning, &text);
        check(sameTuning(c.tuning, loaded), std::string(c.name) + ": every saved setting loads exactly");
        check(sameTable(hi::dsp::tableForSettings(c.tuning), hi::dsp::tableForSettings(loaded)), std::string(c.name) + ": the loaded settings build the same table");
        const bool hasNotes = text.find("\"unequalNotes\"") != std::string::npos;
        check(hasNotes == (c.tuning.tuningMode == hi::dsp::kTuningUnequal), std::string(c.name) + ": only an unequal tuning saves its notes");
    }
    check(hi::dsp::tableForSettings(roundTrip(tritave)).originCents == 200.0, "the unequal tuning loads with Root D's origin");
    check(hi::music::findUnequalPreset(roundTrip(pythagorean).unequal) == &pqtests::builtIn("Pythagorean"),
          "a saved Pythagorean loads as the built-in Pythagorean, so the Tuning menu still names it");
}

// The quantizer's settings away from their defaults, and each channel's quantize strength and period shift, load
// exactly, each channel's under its own key.
void testQuantizerRoundTrip() {
    hi::dsp::QuantaSettings s;
    s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    s.quantizer.strength = 0.73f; s.quantizer.roundMode = 2; s.quantizer.stickinessCents = 7.5f;
    for (int i = 0; i < 16; ++i) { s.channels[i].quantizeStrength = 0.03125f + 0.0625f * (float)i; s.channels[i].periodShift = (i % 11) - 5; }
    std::string text;
    const hi::dsp::QuantaSettings loaded = roundTrip(s, &hi::dsp::settingsToJson, &hi::dsp::settingsFromJson, &text);
    check(sameQuantizer(s, loaded), "the quantizer's settings and each channel's quantize strength and period shift load exactly");
    check(text.find("\"periodShift1\"") != std::string::npos && text.find("\"periodShift16\"") != std::string::npos,
          "each channel's period shift saves as periodShift1 to periodShift16");
    check(text.find("\"quantStrength1\"") != std::string::npos && text.find("\"quantStrength16\"") != std::string::npos,
          "each channel's quantize strength saves as quantStrength1 to quantStrength16");
}

bool sameKnob(const hi::dsp::KnobRandomize& a, const hi::dsp::KnobRandomize& b) {
    return a.on == b.on && a.amount == b.amount && a.chance == b.chance && a.min == b.min && a.max == b.max;
}

bool sameKnobRandomize(const hi::dsp::KnobRandomizeSettings& a, const hi::dsp::KnobRandomizeSettings& b) {
    bool same = true;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) same = same && sameKnob(a.slews[c], b.slews[c]) && sameKnob(a.offsets[c], b.offsets[c]);
    for (int k = 0; k < hi::dsp::kShapeCount; ++k) same = same && sameKnob(a.shapes[k], b.shapes[k]);
    return same;
}

// Each knob's Randomize section away from its defaults, every value its own, loads exactly, each field of each kind
// as an array with an entry per knob.
void testKnobRandomizeRoundTrip() {
    hi::dsp::KnobRandomizeSettings s;
    int n = 0;
    auto unusual = [&n](hi::dsp::KnobRandomize& k, float lo) {
        k.on = n % 2 == 1; k.amount = 0.015625f * (float)(n + 1); k.chance = 0.5f + 0.0078125f * (float)n;
        k.min = lo + 0.001953125f * (float)n; k.max = k.min + 0.25f;
        ++n;
    };
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) { unusual(s.slews[c], 0.125f); unusual(s.offsets[c], -3.5f); }
    for (int k = 0; k < hi::dsp::kShapeCount; ++k) unusual(s.shapes[k], -0.75f);
    std::string text;
    const hi::dsp::KnobRandomizeSettings loaded = roundTrip(s, &hi::dsp::knobRandomizeToJson, &hi::dsp::knobRandomizeFromJson, &text);
    check(sameKnobRandomize(s, loaded), "every knob's tick, Amount, Chance and range load exactly");
    for (const char* key : {"\"rndSlewOn\"", "\"rndOffsetAmount\"", "\"rndShapeChance\"", "\"rndSlewMin\"", "\"rndOffsetMaxPeriods\""})
        check(text.find(key) != std::string::npos, std::string("the knobs' Randomize sections save ") + key);
}

// A key a patch lacks keeps its default.
void testMissingKeysKeepDefaults() {
    json_t* empty = json_object();
    hi::dsp::TuningSettings loaded;
    hi::dsp::tuningFromJson(empty, loaded);
    hi::dsp::QuantaSettings settings;
    hi::dsp::settingsFromJson(empty, settings);
    hi::dsp::KnobRandomizeSettings knobs;
    hi::dsp::knobRandomizeFromJson(empty, knobs);
    json_decref(empty);
    check(sameKnobRandomize(hi::dsp::KnobRandomizeSettings(), knobs), "a patch without the knobs' Randomize keys loads their defaults");
    // An array shorter than the knobs, or an entry of another type, leaves the rest at their defaults
    json_t* partial = json_object();
    json_t* mins = json_array();
    json_array_append_new(mins, json_real(-1.25));
    json_array_append_new(mins, json_string("x"));
    json_object_set_new(partial, "rndOffsetMinPeriods", mins);
    hi::dsp::KnobRandomizeSettings fromPartial;
    hi::dsp::knobRandomizeFromJson(partial, fromPartial);
    json_decref(partial);
    hi::dsp::KnobRandomizeSettings want;
    want.offsets[0].min = -1.25f;
    check(sameKnobRandomize(want, fromPartial), "a short rndOffsetMinPeriods sets channel 1's min alone, and every other entry keeps its default");
    check(sameTuning(hi::dsp::TuningSettings(), loaded), "a patch without the tuning's keys loads its defaults");
    check(sameQuantizer(hi::dsp::QuantaSettings(), settings), "a patch without the quantizer's keys loads its defaults");
    const hi::music::NonOctavePreset* preset = hi::music::findNonOctavePreset(loaded.nonOctaveSteps, loaded.nonOctavePeriodOct);
    check(preset && std::string(preset->name) == "Carlos Alpha", "a patch without the non-octave keys loads Carlos Alpha, a preset");
}

} // namespace

namespace pqtests {
// Returns 0 when every patch JSON test passes.
int run_patch_json_tests() {
    failures = 0;
    testRoundTrips();
    testQuantizerRoundTrip();
    testKnobRandomizeRoundTrip();
    testMissingKeysKeepDefaults();
    if (failures) std::fprintf(stderr, "Patch JSON tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
