// Round trips of CoreState through patch JSON (coreToJson and coreFromJson in CoreState), written as
// Rack writes a patch, with JSON_INDENT(2) and Jansson's default 17 significant digits: a generated tuning
// saves its settings and an unequal tuning its notes, period and name, and each loads back exactly.
#include "../src/core/CoreState.hpp"
#include "../src/core/TuningPresets.hpp"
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

// `s` saved to patch text and loaded into a default CoreState, and whether the text has `key`.
hi::dsp::CoreState roundTrip(const hi::dsp::CoreState& s, std::string* text = nullptr) {
    json_t* saved = json_object();
    hi::dsp::coreToJson(saved, s);
    char* dumped = json_dumps(saved, JSON_INDENT(2));
    json_decref(saved);
    if (text) *text = dumped;
    json_error_t error;
    json_t* loaded = json_loads(dumped, 0, &error);
    std::free(dumped);
    hi::dsp::CoreState out;
    hi::dsp::coreFromJson(loaded, out);
    json_decref(loaded);
    return out;
}

bool sameState(const hi::dsp::CoreState& a, const hi::dsp::CoreState& b) {
    bool same = a.quantStrength == b.quantStrength && a.quantRoundMode == b.quantRoundMode && a.stickinessCents == b.stickinessCents &&
                a.edo == b.edo && a.tuningMode == b.tuningMode && a.nonOctaveSteps == b.nonOctaveSteps && a.nonOctavePeriodOct == b.nonOctavePeriodOct &&
                a.customMaskGeneric == b.customMaskGeneric && a.rootNote == b.rootNote && a.scaleIndex == b.scaleIndex;
    for (int i = 0; i < 16; ++i) same = same && a.qzEnabled[i] == b.qzEnabled[i] && a.periodShift[i] == b.periodShift[i];
    if (a.tuningMode == hi::dsp::kTuningUnequal)
        same = same && a.unequal.offsets == b.unequal.offsets && a.unequal.periodCents == b.unequal.periodCents &&
               a.unequal.name == b.unequal.name;
    return same;
}

hi::dsp::TuningTable tableOf(const hi::dsp::CoreState& s) {
    return hi::dsp::tableForSettings(s.tuningMode, s.edo, s.nonOctaveSteps, s.nonOctavePeriodOct, s.unequal, s.rootNote, s.customMaskGeneric);
}

bool sameTable(const hi::dsp::TuningTable& a, const hi::dsp::TuningTable& b) {
    return a.offsets == b.offsets && a.periodCents == b.periodCents && a.originCents == b.originCents && a.allowed == b.allowed &&
           a.midUp == b.midUp && a.midDn == b.midDn && a.name == b.name;
}

// Settings away from every default, so a key that isn't saved or loaded shows: Carlos Beta, not the default
// Carlos Alpha.
hi::dsp::CoreState unusual() {
    hi::dsp::CoreState s;
    s.quantStrength = 0.73f; s.quantRoundMode = 2; s.stickinessCents = 7.5f;
    const hi::music::NonOctavePreset& beta = hi::music::nonOctavePresets()[1];
    s.edo = 19; s.nonOctaveSteps = beta.steps; s.nonOctavePeriodOct = beta.periodOct;
    s.scaleIndex = 3;
    for (int i = 0; i < 16; ++i) { s.qzEnabled[i] = (i % 3) == 0; s.periodShift[i] = (i % 11) - 5; }
    return s;
}

// A patch saves and loads its tuning, scale and root exactly: 19-EDO with a scale and root 5, Carlos Beta with
// a scale and root 2, the built-in Pythagorean with Root G, which loads as the same built-in, and an unequal
// just tuning of the tritave, 3/1, with Root D, a scale and a name, whose notes, period and name load bit for
// bit and rebuild the same table.
void testRoundTrips() {
    hi::dsp::CoreState edo = unusual();
    edo.tuningMode = hi::dsp::kTuningEdo; edo.rootNote = 5;
    edo.customMaskGeneric = {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0};
    hi::dsp::CoreState beta = unusual();
    beta.tuningMode = hi::dsp::kTuningNonOctave; beta.rootNote = 2;
    beta.customMaskGeneric = {1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1};
    hi::dsp::CoreState pythagorean = unusual();
    pythagorean.tuningMode = hi::dsp::kTuningUnequal; pythagorean.rootNote = 7;
    pythagorean.unequal = pqtests::builtIn("Pythagorean");
    pythagorean.customMaskGeneric = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    hi::dsp::CoreState tritave = unusual();
    tritave.tuningMode = hi::dsp::kTuningUnequal; tritave.rootNote = 2;
    for (double ratio : {1.0, 25.0 / 21.0, 9.0 / 7.0, 7.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 7.0, 7.0 / 3.0, 25.0 / 9.0})
        tritave.unequal.offsets.push_back(1200.0 * std::log2(ratio));
    tritave.unequal.periodCents = 1200.0 * std::log2(3.0);
    tritave.unequal.name = "Just tritave, \"Bohlen-Pierce\" – ü";
    tritave.customMaskGeneric = {1, 0, 1, 1, 0, 1, 0, 1, 1};

    struct Case { const char* name; hi::dsp::CoreState state; };
    for (const Case& c : {Case{"19-EDO", edo}, Case{"Carlos Beta", beta}, Case{"Pythagorean", pythagorean}, Case{"just tritave", tritave}}) {
        std::string text;
        const hi::dsp::CoreState loaded = roundTrip(c.state, &text);
        check(sameState(c.state, loaded), std::string(c.name) + ": every saved setting loads exactly");
        check(sameTable(tableOf(c.state), tableOf(loaded)), std::string(c.name) + ": the loaded settings build the same table");
        const bool hasNotes = text.find("\"unequalNotes\"") != std::string::npos;
        check(hasNotes == (c.state.tuningMode == hi::dsp::kTuningUnequal), std::string(c.name) + ": only an unequal tuning saves its notes");
        check(text.find("\"periodShift1\"") != std::string::npos && text.find("\"periodShift16\"") != std::string::npos,
              std::string(c.name) + ": each channel's period shift saves as periodShift1 to periodShift16");
    }
    check(tableOf(roundTrip(tritave)).originCents == 200.0, "the unequal tuning loads with Root D's origin");
    check(hi::music::findUnequalPreset(roundTrip(pythagorean).unequal) == &pqtests::builtIn("Pythagorean"),
          "a saved Pythagorean loads as the built-in Pythagorean, so the Tuning menu still names it");
}

// A key a patch lacks keeps its default.
void testMissingKeysKeepDefaults() {
    json_t* empty = json_object();
    hi::dsp::CoreState loaded;
    hi::dsp::coreFromJson(empty, loaded);
    json_decref(empty);
    check(sameState(hi::dsp::CoreState(), loaded), "a patch without the quantizer's keys loads its defaults");
    const hi::music::NonOctavePreset* preset = hi::music::findNonOctavePreset(loaded.nonOctaveSteps, loaded.nonOctavePeriodOct);
    check(preset && std::string(preset->name) == "Carlos Alpha", "a patch without the non-octave keys loads Carlos Alpha, a preset");
}

} // namespace

namespace pqtests {
// Returns 0 when every patch JSON test passes.
int run_patch_json_tests() {
    failures = 0;
    testRoundTrips();
    testMissingKeysKeepDefaults();
    if (failures) std::fprintf(stderr, "Patch JSON tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
