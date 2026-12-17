// Round trips of the tuning and the quantizer's settings through patch JSON (tuningToJson, tuningFromJson,
// settingsToJson and settingsFromJson in SettingsJson), written as Rack writes a patch, with JSON_INDENT(2) and
// Jansson's default 17 significant digits: a generated tuning saves its settings and an unequal tuning its notes,
// period and name, and each loads back exactly, a module of 8 channels saves and loads only its own, the preset picked
// saves only while one is, the reference pitch saves as its note and its Hz, and the channels' color picks, the panel's theme, the global display colors and a resizable
// panel's width save and load as their own keys.
// module_check checks every key the module's patch holds.
#include "../src/core/ReferencePitch.hpp"
#include "../src/core/SettingsJson.hpp"
#include "../src/core/ThemeLibrary.hpp"
#include "../src/core/TuningPresets.hpp"
#include "TableCompare.hpp"
#include "TuningLookups.hpp"
#include "../src/core/TuningTable.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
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
                a.scaleIndex == b.scaleIndex && a.reference == b.reference;
    if (a.tuningMode == hi::dsp::kTuningUnequal)
        same = same && a.unequal.offsets == b.unequal.offsets && a.unequal.periodCents == b.unequal.periodCents &&
               a.unequal.name == b.unequal.name;
    return same;
}

// Channel a's and b's settings: both directions' slew options, the CHANGE gate's length, and DEPTH's Depth in steps
// and Steps stay in scale.
bool sameChannel(const hi::dsp::ChannelSettings& a, const hi::dsp::ChannelSettings& b) {
    bool same = a.changeGateSec == b.changeGateSec && a.depthInSteps == b.depthInSteps && a.stepsInScale == b.stepsInScale;
    for (int d = 0; d < hi::dsp::kSlewDirections; ++d)
        same = same && a.everyNote[d] == b.everyNote[d] && a.constantTime[d] == b.constantTime[d];
    return same;
}

// The quantizer's settings, and the first `channels` channels' settings.
bool sameQuantizerAndChannels(const hi::dsp::QuantaSettings& a, const hi::dsp::QuantaSettings& b, int channels = hi::dsp::kChannelCount) {
    bool same = a.quantizer.position == b.quantizer.position && a.quantizer.roundMode == b.quantizer.roundMode &&
                a.quantizer.stickinessCents == b.quantizer.stickinessCents;
    for (int i = 0; i < channels; ++i) same = same && sameChannel(a.channels[i], b.channels[i]);
    return same;
}

using pqtests::sameTable;

// Tuning settings away from every default, so a key that isn't saved or loaded shows: Carlos Beta, not the default
// Carlos Alpha, and Scientific pitch, C4 = 256 Hz, not A4 = 440 Hz.
hi::dsp::TuningSettings unusual() {
    hi::dsp::TuningSettings t;
    const hi::music::NonOctavePreset& beta = hi::music::nonOctavePresets()[1];
    t.edo = 19; t.nonOctaveSteps = beta.steps; t.nonOctavePeriodOct = beta.periodOct;
    t.scaleIndex = 3;
    t.reference.note = 0; t.reference.hz = 256.0;
    return t;
}

// A patch saves and loads its tuning, scale, root and reference pitch exactly: 19-EDO with a scale and root 5, Carlos
// Beta with a scale and root 2, the built-in Pythagorean with Root G, which loads as the same built-in, and an unequal
// just tuning of the tritave, 3/1, with Root D, a scale and a name, whose notes, period and name load bit for
// bit and rebuild the same table, each at C4 = 256 Hz, which the loaded table plays.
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
    check(hi::dsp::tableForSettings(roundTrip(tritave)).shiftCents == hi::dsp::referenceShiftCents(tritave.reference),
          "the loaded table plays the reference's shift");
    check(hi::music::findUnequalPreset(roundTrip(pythagorean).unequal) == &pqtests::builtIn("Pythagorean"),
          "a saved Pythagorean loads as the built-in Pythagorean, so the Tuning menu still names it");
}

// Settings away from their defaults: the quantizer's, channel spreading, and the channels' slew options, each of the
// four a bit of the channel's index, so the 16 channels hold every mix of them and a key loaded into another shows, and
// a CHANGE gate length of its own for each channel.
hi::dsp::QuantaSettings unusualSettings() {
    hi::dsp::QuantaSettings s;
    s.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    s.quantizer.roundMode = 2; s.quantizer.stickinessCents = 7.5f;
    s.output.spreading = true;
    for (int i = 0; i < hi::dsp::kChannelCount; ++i) {
        hi::dsp::ChannelSettings& c = s.channels[i];
        c.everyNote[hi::dsp::kRise] = (i & 1) != 0;
        c.everyNote[hi::dsp::kFall] = (i & 2) != 0;
        c.constantTime[hi::dsp::kRise] = (i & 4) == 0;
        c.constantTime[hi::dsp::kFall] = (i & 8) == 0;
        c.changeGateSec = 0.0137f * (float)(i + 1);
        c.depthInSteps = (i & 3) != 1;
        c.stepsInScale = (i & 3) == 2;
    }
    return s;
}

// The quantizer's settings away from their defaults, and each channel's slew options, CHANGE gate length and depth
// settings, load exactly, each channel's under its own keys, for a module of 16 channels.
void testQuantizerRoundTrip() {
    const hi::dsp::QuantaSettings s = unusualSettings();
    std::string text;
    const hi::dsp::QuantaSettings loaded = roundTrip(s, &saveSettings<16>, &loadSettings<16>, &text);
    check(sameQuantizerAndChannels(s, loaded), "the quantizer's settings and each channel's slew options, gate length and depth settings load exactly");
    for (const char* key : {"everyNoteRise", "everyNoteFall", "constantTimeRise", "constantTimeFall", "changeGateSec", "depthInSteps", "stepsInScale"})
        check(text.find("\"" + std::string(key) + "1\"") != std::string::npos && text.find("\"" + std::string(key) + "16\"") != std::string::npos,
              std::string("each channel's setting saves as ") + key + "1 to " + key + "16");
    check(loaded.output.spreading, "channel spreading loads as saved");
}

// A module of 8 channels, such as PolyQuanta, saves only its own: no key past channel 8, and a load sets only its 8,
// leaving the rest at their defaults.
void testModuleChannelsOnly() {
    const hi::dsp::QuantaSettings s = unusualSettings();
    std::string text;
    const hi::dsp::QuantaSettings loaded = roundTrip(s, &saveSettings<8>, &loadSettings<8>, &text);
    check(sameQuantizerAndChannels(s, loaded, 8), "8 channels' settings load exactly");
    check(text.find("\"constantTimeFall8\"") != std::string::npos && text.find("\"constantTimeFall9\"") == std::string::npos &&
          text.find("\"everyNoteRise9\"") == std::string::npos,
          "a module of 8 saves keys for channels 1 to 8 and none past them");
    const hi::dsp::ChannelSettings defaults;
    bool restDefault = true;
    for (int i = 8; i < hi::dsp::kChannelCount; ++i) restDefault = restDefault && sameChannel(loaded.channels[i], defaults);
    check(restDefault, "a module of 8 loads nothing into channels 9 to 16");
    // A patch saved with 16 channels loads only its first 8 into a module of 8
    std::string sixteen;
    roundTrip(s, &saveSettings<16>, &loadSettings<16>, &sixteen);
    json_error_t error;
    json_t* wide = json_loads(sixteen.c_str(), 0, &error);
    hi::dsp::QuantaSettings narrow;
    hi::dsp::settingsFromJson(wide, narrow, 8);
    json_decref(wide);
    check(sameChannel(narrow.channels[7], s.channels[7]) && sameChannel(narrow.channels[8], defaults),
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
    check(sameTuning(hi::dsp::TuningSettings(), loaded), "a patch without the tuning's keys loads its defaults");
    check(loaded.reference.note == 9 && loaded.reference.hz == 440.0, "a patch without the reference's keys loads A4 = 440 Hz");
    check(sameQuantizerAndChannels(hi::dsp::QuantaSettings(), settings), "a patch without the quantizer's and channels' keys loads their defaults");
    const hi::music::NonOctavePreset* preset = hi::music::findNonOctavePreset(loaded.nonOctaveSteps, loaded.nonOctavePeriodOct);
    check(preset && std::string(preset->name) == "Carlos Alpha", "a patch without the non-octave keys loads Carlos Alpha, a preset");
}

// The reference pitch saves as its note, an integer, and its Hz, a real, at every reference, A4 = 440 Hz included
// (Reference pitch in docs/design.md); a note outside 0 to 11 or not an integer, or a Hz not a number above 0, keeps
// the reference as it was.
void testReferencePitchKeys() {
    hi::dsp::TuningSettings t;
    std::string text;
    roundTrip(t, &text);
    check(text.find("\"referenceNote\": 9") != std::string::npos && text.find("\"referenceHz\": 440.0") != std::string::npos,
          "A4 = 440 Hz saves as its note, 9, and its Hz: " + text);
    for (const hi::music::ReferenceStandard& standard : hi::music::referenceStandards()) {
        t.reference = standard.pitch;
        check(roundTrip(t).reference == standard.pitch, hi::music::referenceRowText(standard) + " loads exactly");
    }
    const char* const wrong[] = {"{\"referenceNote\": 12, \"referenceHz\": 0.0}", "{\"referenceNote\": -1, \"referenceHz\": -415.0}",
                                 "{\"referenceNote\": 9.0, \"referenceHz\": \"415\"}"};
    for (const char* w : wrong) {
        json_t* j = json_loads(w, 0, nullptr);
        hi::dsp::TuningSettings loaded;
        loaded.reference.note = 0; loaded.reference.hz = 256.0;
        hi::dsp::tuningFromJson(j, loaded);
        json_decref(j);
        check(loaded.reference.note == 0 && loaded.reference.hz == 256.0, std::string(w) + " keeps the reference as it was");
    }
}

// The preset picked saves its folder by name, its file and its fingerprint, and loads back exactly; none picked saves no
// key; and a patch without both a folder and a file, or with a folder of another name, loads none picked, as a preset
// the PRESET box saved does, while a pick without a fingerprint of 16 digits loads with none.
void testPresetPick() {
    struct Case { std::string what; int folder; std::string file; uint64_t fingerprint; };
    const Case cases[] = {
        {"a user preset", hi::dsp::kUserPresets, "My pad.vcvm", 0x0123456789abcdefULL},
        {"a factory preset in a subfolder", hi::dsp::kFactoryPresets, "02_Chords/01_Major triad.vcvm", 0xfedcba9876543210ULL},
        {"a user preset named with a quote and a cent sign", hi::dsp::kUserPresets, "Pad \"5¢\".vcvm", 1},
    };
    for (const Case& c : cases) {
        hi::dsp::PresetPick pick;
        pick.folder = c.folder;
        pick.file = c.file;
        pick.fingerprint = c.fingerprint;
        std::string text;
        const hi::dsp::PresetPick loaded = roundTrip(pick, &hi::dsp::presetToJson, &hi::dsp::presetFromJson, &text);
        check(loaded == pick, c.what + " loads back as saved");
        check(text.find(c.folder == hi::dsp::kUserPresets ? "\"presetFolder\": \"user\"" : "\"presetFolder\": \"factory\"") != std::string::npos,
              c.what + " saves its folder by name");
    }
    json_t* none = json_object();
    hi::dsp::presetToJson(none, hi::dsp::PresetPick());
    check(json_object_size(none) == 0, "none picked saves no key");
    json_decref(none);
    struct Load { const char* patch; bool picked; uint64_t fingerprint; };
    const Load loads[] = {
        {"{}", false, 0}, {"{\"presetFile\": \"Pad.vcvm\"}", false, 0}, {"{\"presetFolder\": \"user\"}", false, 0},
        {"{\"presetFolder\": \"other\", \"presetFile\": \"Pad.vcvm\"}", false, 0},
        {"{\"presetFolder\": 0, \"presetFile\": \"Pad.vcvm\"}", false, 0},
        {"{\"presetFolder\": \"user\", \"presetFile\": \"Pad.vcvm\"}", true, 0},
        {"{\"presetFolder\": \"user\", \"presetFile\": \"Pad.vcvm\", \"presetFingerprint\": \"12\"}", true, 0},
    };
    for (const Load& l : loads) {
        json_error_t error;
        json_t* j = json_loads(l.patch, 0, &error);
        hi::dsp::PresetPick loaded;
        hi::dsp::presetFromJson(j, loaded);
        json_decref(j);
        check(loaded.picked() == l.picked && loaded.fingerprint == l.fingerprint,
              std::string("the patch ") + l.patch + (l.picked ? " loads its pick with no fingerprint" : " loads none picked"));
    }
}

// A module's JSON from its text.
json_t* moduleJson(const char* text) {
    json_error_t error;
    return json_loads(text, 0, &error);
}

// The fingerprint of what a preset holds changes with any knob, setting or channel name, but not with the pick,
// bypass or the order of the data's keys, and a preset's data loses the pick and keeps the names.
void testPresetFingerprint() {
    const char* base = "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}";
    struct Case { std::string what; const char* text; bool same; };
    const Case cases[] = {
        {"a knob turned", "{\"params\": [{\"id\": 0, \"value\": 0.25}], \"data\": {\"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", false},
        {"a setting changed", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"stickinessCents\": 7.0, \"channelNames\": [\"A\"]}}", false},
        {"a channel renamed", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"stickinessCents\": 5.0, \"channelNames\": [\"BASS\"]}}", false},
        {"a preset picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"presetFolder\": \"user\", \"presetFile\": \"P.vcvm\", \"presetFingerprint\": \"0000000000000001\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"the module bypassed", "{\"bypass\": true, \"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"a theme's color picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"themeColor\": \"red\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"a theme's mode picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"themeMode\": \"dark\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"a channel's color picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"channelColors\": [\"green\"], \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", false},
        {"a channel's CV color picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"channelCvColors\": [\"red\"], \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", false},
        {"the display color picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"displayColor\": \"red\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"the display's Channels picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"displayChannelsColor\": \"blue\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"the display's CV picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"displayCvColor\": \"reverse\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"the readouts' units picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"outputUnits\": \"cents\", \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", true},
        {"a reference pitch picked", "{\"params\": [{\"id\": 0, \"value\": 0.5}], \"data\": {\"referenceHz\": 415.0, \"stickinessCents\": 5.0, \"channelNames\": [\"A\"]}}", false},
        {"the data's keys in another order", "{\"data\": {\"channelNames\": [\"A\"], \"stickinessCents\": 5.0}, \"params\": [{\"id\": 0, \"value\": 0.5}]}", true},
    };
    json_t* b = moduleJson(base);
    const uint64_t print = hi::dsp::presetFingerprint(b);
    for (const Case& c : cases) {
        json_t* j = moduleJson(c.text);
        check(j && (hi::dsp::presetFingerprint(j) == print) == c.same, c.what + (c.same ? " leaves the fingerprint" : " changes the fingerprint"));
        json_decref(j);
    }
    json_t* data = json_object_get(b, "data");
    json_object_set_new(data, "presetFolder", json_string("user"));
    json_object_set_new(data, "presetFile", json_string("P.vcvm"));
    json_object_set_new(data, "presetFingerprint", json_string("0000000000000001"));
    json_object_set_new(data, "themeColor", json_string("red"));
    json_object_set_new(data, "themeMode", json_string("dark"));
    json_object_set_new(data, "displayColor", json_string("matchTheme"));
    json_object_set_new(data, "displayChannelsColor", json_string("blue"));
    json_object_set_new(data, "displayCvColor", json_string("reverse"));
    json_object_set_new(data, "outputUnits", json_string("cents"));
    json_object_set_new(data, "referenceNote", json_integer(9));
    json_object_set_new(data, "referenceHz", json_real(415.0));
    json_t* colors = json_array();
    json_array_append_new(colors, json_string("green"));
    json_object_set_new(data, "channelColors", colors);
    json_t* cvColors = json_array();
    json_array_append_new(cvColors, json_string("red"));
    json_object_set_new(data, "channelCvColors", cvColors);
    hi::dsp::dropNonPresetKeys(data);
    check(!json_object_get(data, "presetFolder") && !json_object_get(data, "presetFile") && !json_object_get(data, "presetFingerprint"),
          "a preset's data loses the pick");
    check(!json_object_get(data, "themeColor") && !json_object_get(data, "themeMode"), "a preset's data loses the panel's theme");
    check(!json_object_get(data, "displayColor") && !json_object_get(data, "displayChannelsColor") && !json_object_get(data, "displayCvColor"),
          "a preset's data loses the global display colors");
    check(!json_object_get(data, "outputUnits"), "a preset's data loses the readouts' units");
    check(json_object_get(data, "channelNames") && json_object_get(data, "channelColors") && json_object_get(data, "channelCvColors") &&
              json_object_get(data, "stickinessCents") && json_object_get(data, "referenceNote") && json_object_get(data, "referenceHz"),
          "a preset's data keeps the names, the channels' color picks, and the settings, the reference pitch included");
    json_decref(b);
}

// The words a patch and the plugin's settings have saved a theme as: Default's and the nine shipped themes' ids, which
// every saved patch, preset and settings file holds, so each must load the same theme (Panel theme in docs/design.md).
const char* const kThemeWords[] = {"default", "white", "red", "orange", "yellow", "green", "blue", "indigo", "violet", "rainbow"};

// The id a theme word loads as: Default's empty id, or the word itself.
std::string themeIdOfWord(const std::string& word) { return word == "default" ? std::string() : word; }

// The panel's theme saves its theme and its mode as their words, whatever the pick, Default included, and each word
// saved loads back as its theme and saves again the same, apart from the other part; a word no theme read has, such as
// a user's theme whose file has gone, loads as that missing theme and saves again the same (Themes users build in
// docs/design.md); a patch without one, or with an empty word or a value that isn't a string, or a mode that isn't a
// mode's word, keeps that part of the pick the module had, so a preset the PRESET box saved, which leaves them out,
// keeps the module's own when it's recalled (Presets of its own).
void testPanelTheme() {
    using hi::ui::Theme;
    using hi::ui::ThemeMode;
    for (const char* word : kThemeWords)
        for (ThemeMode mode : hi::ui::kThemeModePicks) {
            const std::string what = std::string("the patch's theme \"") + word + "\" in " + hi::ui::themeModeName(mode);
            json_t* patch = json_object();
            json_object_set_new(patch, "themeColor", json_string(word));
            json_object_set_new(patch, "themeMode", json_string(hi::ui::themeModeWord(mode)));
            Theme loaded(std::string(word) == "red" ? "blue" : "red", mode == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark);
            hi::dsp::panelThemeFromJson(patch, loaded);
            json_decref(patch);
            check(loaded == Theme(themeIdOfWord(word), mode), what + " loads as its theme and mode");
            json_t* saved = json_object();
            hi::dsp::panelThemeToJson(saved, loaded);
            const char* themeWord = json_string_value(json_object_get(saved, "themeColor"));
            const char* modeWord = json_string_value(json_object_get(saved, "themeMode"));
            check(themeWord && modeWord && std::string(themeWord) == word && std::string(modeWord) == hi::ui::themeModeWord(mode),
                  what + " saves again as its words");
            json_decref(saved);
        }
    json_t* half = moduleJson("{\"themeColor\": \"violet\"}");
    Theme halfLoaded("red", ThemeMode::Light);
    hi::dsp::panelThemeFromJson(half, halfLoaded);
    json_decref(half);
    check(halfLoaded == Theme("violet", ThemeMode::Light), "the patch {\"themeColor\": \"violet\"} loads Violet and keeps the module's mode");
    for (const char* kept : {"{}", "{\"themeColor\": \"\"}", "{\"themeColor\": 2, \"themeMode\": null}"}) {
        json_t* j = moduleJson(kept);
        Theme loaded("green", ThemeMode::Auto);
        hi::dsp::panelThemeFromJson(j, loaded);
        json_decref(j);
        check(loaded == Theme("green", ThemeMode::Auto), std::string("the patch ") + kept + " keeps the module's pick");
    }
    const struct { const char* patch; const char* id; } missing[] = {
        {"{\"themeColor\": \"Red\", \"themeMode\": \"Dark\"}", "Red"},
        {"{\"themeColor\": \"black\", \"themeMode\": \"orange\"}", "black"},
        {"{\"themeColor\": \"purple\"}", "purple"}};
    for (const auto& m : missing) {
        json_t* j = moduleJson(m.patch);
        Theme loaded("green", ThemeMode::Auto);
        hi::dsp::panelThemeFromJson(j, loaded);
        json_decref(j);
        json_t* saved = json_object();
        hi::dsp::panelThemeToJson(saved, loaded);
        const char* themeWord = json_string_value(json_object_get(saved, "themeColor"));
        check(loaded == Theme(m.id, ThemeMode::Auto) && hi::ui::themeMissing(m.id) && themeWord && std::string(themeWord) == m.id,
              std::string("the patch ") + m.patch + " loads the missing theme " + m.id + ", keeping the module's mode, and saves it again");
        json_decref(saved);
    }
}

// The readouts' units save as their word, whatever the pick, and load back; a patch without them, or with a value that
// isn't one of the words, keeps the pick the module had, so a preset the PRESET box saved, which leaves them out, keeps
// the module's own when it's recalled (Output units in docs/design.md).
void testOutputUnits() {
    using hi::ui::OutputUnits;
    for (OutputUnits pick : hi::ui::kOutputUnitsPicks) {
        json_t* saved = json_object();
        hi::dsp::outputUnitsToJson(saved, pick);
        const char* word = json_string_value(json_object_get(saved, "outputUnits"));
        check(word && std::string(word) == hi::ui::outputUnitsWord(pick), std::string("a pick of ") + hi::ui::outputUnitsName(pick) + " saves as its word");
        OutputUnits loaded = pick == OutputUnits::Hertz ? OutputUnits::CentsFromA4 : OutputUnits::Hertz;
        hi::dsp::outputUnitsFromJson(saved, loaded);
        json_decref(saved);
        check(loaded == pick, std::string("a pick of ") + hi::ui::outputUnitsName(pick) + " loads back as saved");
    }
    for (const char* kept : {"{}", "{\"outputUnits\": \"Hertz\"}", "{\"outputUnits\": \"hz\"}", "{\"outputUnits\": \"cents\"}", "{\"outputUnits\": 0}",
                             "{\"outputUnits\": null}"}) {
        json_t* j = moduleJson(kept);
        OutputUnits loaded = OutputUnits::CentsFromReference;
        hi::dsp::outputUnitsFromJson(j, loaded);
        json_decref(j);
        check(loaded == OutputUnits::CentsFromReference, std::string("the patch ") + kept + " keeps the module's units");
    }
}

// Every pick a setting offers: its rules, in its menu's order, then the eight colors
std::vector<hi::ui::ColorPick> picksOf(const hi::ui::PickRules& rules) {
    std::vector<hi::ui::ColorPick> picks(rules.begin(), rules.end());
    for (hi::ui::LitColor color : hi::ui::kLitColors) picks.push_back(hi::ui::pickOf(color));
    return picks;
}

// A pick other than `pick`, Red's or else Green's
hi::ui::ColorPick otherPick(hi::ui::ColorPick pick) {
    return pick == hi::ui::pickOf(hi::ui::LitColor::Red) ? hi::ui::pickOf(hi::ui::LitColor::Green) : hi::ui::pickOf(hi::ui::LitColor::Red);
}

// The channels' color picks save as arrays of their words in channel order, only the module's channels, and load back,
// each into its own, every pick each setting offers over two patches: a color's Match global and the eight colors, and
// a CV color's Match global, Match channel and the eight. A patch without them, or with an entry that isn't a word its
// setting offers, such as "rainbow" or "matchChannel" in a channel's color, or the retired "match", keeps that channel's
// pick as it was. Every channel's two picks differ, and no two of the 8 channels have the same pair, so a load that
// swaps the two arrays or two channels fails.
void testChannelColors() {
    using hi::ui::ColorPick;
    const std::vector<ColorPick> colorPicks = picksOf(hi::ui::kChannelColorPicks);
    const std::vector<ColorPick> cvPicks = picksOf(hi::ui::kChannelCvPicks);
    std::set<ColorPick> savedColors, savedCvs;
    for (int round = 0; round < 2; ++round) {
        hi::ui::DisplayColors picked(8);
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            picked.colors[c] = colorPicks[(size_t)(c + 8 * round) % colorPicks.size()];
            picked.cvColors[c] = cvPicks[(size_t)(c + 3 + 8 * round) % cvPicks.size()];
        }
        json_t* saved = json_object();
        hi::dsp::channelColorsToJson(saved, picked, 8);
        auto savesWords = [saved](const char* key, const std::function<const char*(int)>& wordOf) {
            const json_t* a = json_object_get(saved, key);
            bool words = a && json_is_array(a) && json_array_size(a) == 8;
            for (int c = 0; words && c < 8; ++c) {
                const char* word = json_string_value(json_array_get(a, (size_t)c));
                words = word && std::string(word) == wordOf(c);
            }
            return words;
        };
        check(savesWords("channelColors", [&picked](int c) { return hi::ui::colorPickWord(picked.colors[c]); }),
              "8 channels' colors save as an array of their 8 words in channel order");
        check(savesWords("channelCvColors", [&picked](int c) { return hi::ui::colorPickWord(picked.cvColors[c]); }),
              "8 channels' CV colors save as an array of their 8 words in channel order");
        hi::ui::DisplayColors loaded(8);
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            loaded.colors[c] = otherPick(picked.colors[c]);
            loaded.cvColors[c] = otherPick(picked.cvColors[c]);
        }
        const hi::ui::DisplayColors before = loaded;
        hi::dsp::channelColorsFromJson(saved, loaded, 8);
        json_decref(saved);
        bool same = true, sameCv = true;
        for (int c = 0; c < 8; ++c) {
            same = same && loaded.colors[c] == picked.colors[c];
            sameCv = sameCv && loaded.cvColors[c] == picked.cvColors[c];
            savedColors.insert(picked.colors[c]);
            savedCvs.insert(picked.cvColors[c]);
        }
        for (int c = 8; c < hi::dsp::kChannelCount; ++c) {
            same = same && loaded.colors[c] == before.colors[c];
            sameCv = sameCv && loaded.cvColors[c] == before.cvColors[c];
        }
        check(same, "8 channels' colors load back as saved, and the channels past them keep theirs");
        check(sameCv, "8 channels' CV colors load back as saved, and the channels past them keep theirs");
    }
    check(savedColors.size() == colorPicks.size() && savedCvs.size() == cvPicks.size(), "the two patches hold every pick a channel's two colors offer");
    for (const char* kept : {"{}", "{\"channelColors\": \"green\", \"channelCvColors\": \"red\"}",
                             "{\"channelColors\": [\"Green\", 3, null], \"channelCvColors\": [\"Match global\", 3, null]}",
                             "{\"channelColors\": [\"rainbow\", \"matchChannel\", \"match\"], \"channelCvColors\": [\"rainbow\", \"reverse\", \"match\"]}"}) {
        json_t* j = moduleJson(kept);
        hi::ui::DisplayColors held(8);
        held.colors[0] = held.colors[1] = held.colors[2] = hi::ui::pickOf(hi::ui::LitColor::Red);
        held.cvColors[0] = held.cvColors[1] = held.cvColors[2] = hi::ui::pickOf(hi::ui::LitColor::White);
        const hi::ui::DisplayColors before = held;
        hi::dsp::channelColorsFromJson(j, held, 8);
        json_decref(j);
        bool keptColors = true, keptCvs = true;
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            keptColors = keptColors && held.colors[c] == before.colors[c];
            keptCvs = keptCvs && held.cvColors[c] == before.cvColors[c];
        }
        check(keptColors, std::string("the patch ") + kept + " keeps the channels' colors");
        check(keptCvs, std::string("the patch ") + kept + " keeps the channels' CV colors");
    }
}

// The global display colors save as their words, whatever they are, a new module's included, and load back, every pick
// each offers: the display color's Match theme and the eight colors, "Channels ▸"'s Match global, Rainbow and the
// eight, and "CV ▸"'s Match channel, Reverse and the eight. A patch without them, or with a value that isn't a word its
// setting offers, such as another rule in the display color, Match channel in "Channels ▸" or Match global in "CV ▸",
// keeps the module's own, so a preset the PRESET box saved, which leaves them out, keeps the module's own when it's
// recalled.
void testDisplayColors() {
    using hi::ui::ColorPick;
    using hi::ui::LitColor;
    const std::vector<ColorPick> displayPicks = picksOf(hi::ui::kGlobalDisplayPicks);
    const std::vector<ColorPick> channelsPicks = picksOf(hi::ui::kGlobalChannelPicks);
    const std::vector<ColorPick> cvPicks = picksOf(hi::ui::kGlobalCvPicks);
    check(hi::ui::GlobalColors().display == ColorPick::MatchTheme, "a new module's display color is Match theme");
    for (size_t i = 0; i < channelsPicks.size(); ++i) {
        hi::ui::GlobalColors g;
        g.display = displayPicks[i % displayPicks.size()];
        g.channels = channelsPicks[i];
        g.cv = cvPicks[(i + 3) % cvPicks.size()];
        json_t* saved = json_object();
        hi::dsp::displayColorsToJson(saved, g);
        const char* display = json_string_value(json_object_get(saved, "displayColor"));
        const char* channels = json_string_value(json_object_get(saved, "displayChannelsColor"));
        const char* cv = json_string_value(json_object_get(saved, "displayCvColor"));
        const std::string what = std::string(hi::ui::colorPickName(g.display)) + ", Channels " + hi::ui::colorPickName(g.channels) + " and CV " + hi::ui::colorPickName(g.cv);
        check(display && channels && cv && std::string(display) == hi::ui::colorPickWord(g.display) &&
                  std::string(channels) == hi::ui::colorPickWord(g.channels) && std::string(cv) == hi::ui::colorPickWord(g.cv),
              what + " save as their words");
        hi::ui::GlobalColors loaded;
        loaded.display = otherPick(g.display);
        loaded.channels = otherPick(g.channels);
        loaded.cv = otherPick(g.cv);
        hi::dsp::displayColorsFromJson(saved, loaded);
        json_decref(saved);
        check(loaded.display == g.display && loaded.channels == g.channels && loaded.cv == g.cv, what + " load back as saved");
    }
    for (const char* kept : {"{}", "{\"displayColor\": \"Red\", \"displayChannelsColor\": \"Rainbow\", \"displayCvColor\": \"Reverse\"}",
                             "{\"displayColor\": \"rainbow\", \"displayChannelsColor\": \"matchChannel\", \"displayCvColor\": \"matchGlobal\"}",
                             "{\"displayColor\": \"matchGlobal\", \"displayChannelsColor\": \"reverse\", \"displayCvColor\": \"rainbow\"}",
                             "{\"displayColor\": 3, \"displayChannelsColor\": null, \"displayCvColor\": \"match\"}"}) {
        json_t* j = moduleJson(kept);
        hi::ui::GlobalColors loaded;
        loaded.display = hi::ui::pickOf(LitColor::White);
        loaded.channels = hi::ui::pickOf(LitColor::Blue);
        loaded.cv = hi::ui::pickOf(LitColor::Violet);
        hi::dsp::displayColorsFromJson(j, loaded);
        json_decref(j);
        check(loaded.display == hi::ui::pickOf(LitColor::White) && loaded.channels == hi::ui::pickOf(LitColor::Blue) && loaded.cv == hi::ui::pickOf(LitColor::Violet),
              std::string("the patch ") + kept + " keeps the global display colors");
    }
}

// The plugin's default theme saves in the plugin's settings as its theme's and its mode's words, and each theme's
// word saved loads back as its theme and saves again the same, apart from the mode; a word no theme read has loads as
// that missing theme and saves again the same (Themes users build in docs/design.md); settings without one, or with
// "default", an empty word, a value that isn't a string, or a mode but "light", "dark" or "auto", keep that part of the
// default as it was, so Default, which isn't a default, never loads.
void testDefaultTheme() {
    using hi::ui::Theme;
    using hi::ui::ThemeMode;
    for (const char* word : kThemeWords) {
        if (std::string(word) == "default") continue;
        for (ThemeMode mode : hi::ui::kThemeModes) {
            const std::string what = std::string("the settings' default theme \"") + word + "\" in " + hi::ui::themeModeName(mode);
            json_t* settings = json_object();
            json_object_set_new(settings, "defaultThemeColor", json_string(word));
            json_object_set_new(settings, "defaultThemeMode", json_string(hi::ui::themeModeWord(mode)));
            Theme loaded(std::string(word) == "orange" ? "blue" : "orange", mode == ThemeMode::Auto ? ThemeMode::Light : ThemeMode::Auto);
            hi::dsp::defaultThemeFromJson(settings, loaded);
            json_decref(settings);
            check(loaded == Theme(word, mode), what + " loads as its theme and mode");
            json_t* saved = json_object();
            hi::dsp::defaultThemeToJson(saved, loaded);
            const char* themeWord = json_string_value(json_object_get(saved, "defaultThemeColor"));
            const char* modeWord = json_string_value(json_object_get(saved, "defaultThemeMode"));
            check(themeWord && modeWord && std::string(themeWord) == word && std::string(modeWord) == hi::ui::themeModeWord(mode),
                  what + " saves again as its words");
            json_decref(saved);
        }
    }
    for (const char* kept : {"{}", "{\"defaultThemeColor\": \"default\", \"defaultThemeMode\": \"default\"}",
                             "{\"defaultThemeColor\": \"\", \"defaultThemeMode\": 2}"}) {
        json_t* j = moduleJson(kept);
        Theme loaded("green", ThemeMode::Dark);
        hi::dsp::defaultThemeFromJson(j, loaded);
        json_decref(j);
        check(loaded == Theme("green", ThemeMode::Dark), std::string("the settings ") + kept + " keep the default");
    }
    const struct { const char* settings; const char* id; } missing[] = {
        {"{\"defaultThemeColor\": \"purple\"}", "purple"},
        {"{\"defaultThemeColor\": \"Purple\", \"defaultThemeMode\": 2}", "Purple"}};
    for (const auto& m : missing) {
        json_t* j = moduleJson(m.settings);
        Theme loaded("green", ThemeMode::Dark);
        hi::dsp::defaultThemeFromJson(j, loaded);
        json_decref(j);
        json_t* saved = json_object();
        hi::dsp::defaultThemeToJson(saved, loaded);
        const char* themeWord = json_string_value(json_object_get(saved, "defaultThemeColor"));
        check(loaded == Theme(m.id, ThemeMode::Dark) && hi::ui::themeMissing(m.id) && themeWord && std::string(themeWord) == m.id,
              std::string("the settings ") + m.settings + " load the missing theme " + m.id + " as the default, keeping its mode, and save it again");
        json_decref(saved);
    }
}

// A resizable panel's width saves as an integer and loads back, and a patch without it, or with anything but an integer
// of at least 1, keeps the width the module had.
void testPanelWidth() {
    for (int hp : {1, 2, 48, 200}) {
        json_t* saved = json_object();
        hi::dsp::panelWidthToJson(saved, hp);
        int loaded = 7;
        hi::dsp::panelWidthFromJson(saved, loaded);
        check(json_is_integer(json_object_get(saved, "width")) && loaded == hp, std::to_string(hp) + " HP saves and loads back as saved");
        json_decref(saved);
    }
    for (const char* kept : {"{}", "{\"width\": 0}", "{\"width\": -3}", "{\"width\": 4.0}", "{\"width\": \"4\"}"}) {
        json_t* j = moduleJson(kept);
        int loaded = 7;
        hi::dsp::panelWidthFromJson(j, loaded);
        json_decref(j);
        check(loaded == 7, std::string("the patch ") + kept + " keeps the module's width");
    }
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
    testReferencePitchKeys();
    testPresetPick();
    testPresetFingerprint();
    testPanelTheme();
    testOutputUnits();
    testChannelColors();
    testDisplayColors();
    testPanelWidth();
    testDefaultTheme();
    if (failures) std::fprintf(stderr, "Patch JSON tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
