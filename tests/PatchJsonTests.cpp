// Round trips of the tuning and the quantizer's settings through patch JSON (tuningToJson, tuningFromJson,
// settingsToJson and settingsFromJson in SettingsJson), written as Rack writes a patch, with JSON_INDENT(2) and
// Jansson's default 17 significant digits: a generated tuning saves its settings and an unequal tuning its notes,
// period and name, and each loads back exactly, and a module of 8 channels saves and loads only its own. module_check
// checks every key the module's patch holds.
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

// The settings of a module of N channels, saved and loaded.
template <int N> void saveSettings(json_t* root, const hi::dsp::QuantaSettings& s) noexcept { hi::dsp::settingsToJson(root, s, N); }
template <int N> void loadSettings(const json_t* root, hi::dsp::QuantaSettings& s) noexcept { hi::dsp::settingsFromJson(root, s, N); }

bool sameTuning(const hi::dsp::TuningSettings& a, const hi::dsp::TuningSettings& b) {
    bool same = a.edo == b.edo && a.tuningMode == b.tuningMode && a.nonOctaveSteps == b.nonOctaveSteps &&
                a.nonOctavePeriodOct == b.nonOctavePeriodOct && a.mask == b.mask && a.rootNote == b.rootNote &&
                a.scaleIndex == b.scaleIndex;
    if (a.tuningMode == hi::dsp::kTuningUnequal)
        same = same && a.unequal.offsets == b.unequal.offsets && a.unequal.periodCents == b.unequal.periodCents &&
               a.unequal.name == b.unequal.name;
    return same;
}

// The quantizer's settings, and the first `channels` channels' quantize strength and period shift.
bool sameQuantizer(const hi::dsp::QuantaSettings& a, const hi::dsp::QuantaSettings& b, int channels = hi::dsp::kChannelCount) {
    bool same = a.quantizer.position == b.quantizer.position && a.quantizer.roundMode == b.quantizer.roundMode &&
                a.quantizer.stickinessCents == b.quantizer.stickinessCents;
    for (int i = 0; i < channels; ++i)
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

// Settings away from their defaults: the quantizer's, channel spreading, and every channel's quantize strength, period
// shift, scale and slew.
hi::dsp::QuantaSettings unusualSettings() {
    hi::dsp::QuantaSettings s;
    s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    s.quantizer.roundMode = 2; s.quantizer.stickinessCents = 7.5f;
    s.output.spreading = true;
    for (int i = 0; i < hi::dsp::kChannelCount; ++i) {
        s.channels[i].quantizeStrength = 0.03125f + 0.0625f * (float)i;
        s.channels[i].periodShift = (i % 11) - 5;
        s.channels[i].preScale = 2.f + 0.25f * (float)i;
        s.channels[i].slew = false;
    }
    return s;
}

// The quantizer's settings away from their defaults, and each channel's quantize strength and period shift, load
// exactly, each channel's under its own key, for a module of 16 channels.
void testQuantizerRoundTrip() {
    const hi::dsp::QuantaSettings s = unusualSettings();
    std::string text;
    const hi::dsp::QuantaSettings loaded = roundTrip(s, &saveSettings<16>, &loadSettings<16>, &text);
    check(sameQuantizer(s, loaded), "the quantizer's settings and each channel's quantize strength and period shift load exactly");
    check(text.find("\"periodShift1\"") != std::string::npos && text.find("\"periodShift16\"") != std::string::npos,
          "each channel's period shift saves as periodShift1 to periodShift16");
    check(text.find("\"quantStrength1\"") != std::string::npos && text.find("\"quantStrength16\"") != std::string::npos,
          "each channel's quantize strength saves as quantStrength1 to quantStrength16");
    check(loaded.output.spreading, "channel spreading loads as saved");
}

// A module of 8 channels, such as PolyQuanta, saves only its own: no key past channel 8, a scale for each of its 8, and
// no slew bit past its 8th, and a load sets only its 8, leaving the rest at their defaults.
void testModuleChannelsOnly() {
    const hi::dsp::QuantaSettings s = unusualSettings();
    std::string text;
    const hi::dsp::QuantaSettings loaded = roundTrip(s, &saveSettings<8>, &loadSettings<8>, &text);
    check(sameQuantizer(s, loaded, 8), "8 channels' quantize strengths and period shifts load exactly");
    check(text.find("\"periodShift8\"") != std::string::npos && text.find("\"periodShift9\"") == std::string::npos &&
          text.find("\"quantStrength9\"") == std::string::npos && text.find("\"vibratoOn9\"") == std::string::npos,
          "a module of 8 saves keys for channels 1 to 8 and none past them");
    json_error_t error;
    json_t* root = json_loads(text.c_str(), 0, &error);
    const json_t* scales = json_object_get(root, "preScale");
    check(json_is_array(scales) && json_array_size(scales) == 8, "a module of 8 saves 8 scales");
    check(json_integer_value(json_object_get(root, "slewDisabledMask")) == 0xff, "a module of 8 saves a slew bit for each of its 8 alone");
    json_decref(root);
    const hi::dsp::ChannelSettings defaults;
    bool restDefault = true;
    for (int i = 8; i < hi::dsp::kChannelCount; ++i)
        restDefault = restDefault && loaded.channels[i].quantizeStrength == defaults.quantizeStrength &&
                      loaded.channels[i].preScale == defaults.preScale && loaded.channels[i].slew == defaults.slew;
    check(restDefault, "a module of 8 loads nothing into channels 9 to 16");
    // A patch saved with 16 channels loads only its first 8 into a module of 8
    std::string sixteen;
    roundTrip(s, &saveSettings<16>, &loadSettings<16>, &sixteen);
    json_t* wide = json_loads(sixteen.c_str(), 0, &error);
    hi::dsp::QuantaSettings narrow;
    hi::dsp::settingsFromJson(wide, narrow, 8);
    json_decref(wide);
    check(narrow.channels[7].periodShift == s.channels[7].periodShift && narrow.channels[8].periodShift == defaults.periodShift,
          "a patch of 16 channels loads its first 8 into a module of 8");
}

// A key a patch lacks keeps its default.
void testMissingKeysKeepDefaults() {
    json_t* empty = json_object();
    hi::dsp::TuningSettings loaded;
    hi::dsp::tuningFromJson(empty, loaded);
    hi::dsp::QuantaSettings settings;
    hi::dsp::settingsFromJson(empty, settings, hi::dsp::kChannelCount);
    json_decref(empty);
    // An array shorter than the channels, or an entry of another type, leaves the rest at their defaults
    json_t* partial = json_object();
    json_t* scales = json_array();
    json_array_append_new(scales, json_real(0.5));
    json_array_append_new(scales, json_string("x"));
    json_object_set_new(partial, "preScale", scales);
    hi::dsp::QuantaSettings fromPartial;
    hi::dsp::settingsFromJson(partial, fromPartial, hi::dsp::kChannelCount);
    json_decref(partial);
    const float unity = hi::dsp::ChannelSettings().preScale;
    bool restKeepDefault = true;
    for (int c = 1; c < hi::dsp::kChannelCount; ++c) restKeepDefault = restKeepDefault && fromPartial.channels[c].preScale == unity;
    check(fromPartial.channels[0].preScale == 0.5f && restKeepDefault, "a short preScale sets channel 1's scale alone, and every other channel keeps its default");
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
    testModuleChannelsOnly();
    testMissingKeysKeepDefaults();
    if (failures) std::fprintf(stderr, "Patch JSON tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
