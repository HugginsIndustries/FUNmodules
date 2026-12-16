// SettingsJson: each setting's patch key and JSON type. A patch saves booleans as JSON booleans, counts and choices as
// integers, and every other number as a real, which Rack writes with 17 significant digits, so each loads bit for bit.
// A real loads from any number, and a boolean or an integer only from its own type.
#include "SettingsJson.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace hi { namespace dsp {

namespace {

// Channel i's key, such as "everyNoteRise1" for channel 0.
std::string channelKey(const char* name, int i) { return std::string(name) + std::to_string(i + 1); }

void setBool(json_t* root, const std::string& key, bool value) { json_object_set_new(root, key.c_str(), json_boolean(value)); }
void setInt(json_t* root, const std::string& key, int value) { json_object_set_new(root, key.c_str(), json_integer(value)); }
void setReal(json_t* root, const std::string& key, double value) { json_object_set_new(root, key.c_str(), json_real(value)); }

// Each reader leaves its field as it was when the key is missing or holds a type it doesn't read.
void getBool(const json_t* root, const std::string& key, bool& dst) {
    const json_t* j = json_object_get(root, key.c_str());
    if (j && json_is_boolean(j)) dst = json_is_true(j);
}
void getInt(const json_t* root, const std::string& key, int& dst) {
    const json_t* j = json_object_get(root, key.c_str());
    if (j && json_is_integer(j)) dst = (int)json_integer_value(j);
}
void getFloat(const json_t* root, const std::string& key, float& dst) {
    const json_t* j = json_object_get(root, key.c_str());
    if (j && json_is_number(j)) dst = (float)json_number_value(j);
}

// Entry i of the array `key`, or nullptr when the patch lacks the key or the entry.
const json_t* entry(const json_t* root, const std::string& key, int i) {
    const json_t* a = json_object_get(root, key.c_str());
    return (a && json_is_array(a) && (size_t)i < json_array_size(a)) ? json_array_get(a, (size_t)i) : nullptr;
}

} // namespace

void quantizerToJson(json_t* root, const QuantizerSettings& q) noexcept {
    setInt(root, "quantizerPos", q.position);
    setInt(root, "quantRoundMode", q.roundMode);
    setReal(root, "stickinessCents", q.stickinessCents);
}

void quantizerFromJson(const json_t* root, QuantizerSettings& q) noexcept {
    getInt(root, "quantizerPos", q.position);
    getInt(root, "quantRoundMode", q.roundMode);
    getFloat(root, "stickinessCents", q.stickinessCents);
}

void strumToJson(json_t* root, const StrumSettings& strum) noexcept {
    setBool(root, "strumEnabled", strum.enabled);
    setInt(root, "strumMode", strum.direction);
    setReal(root, "strumMs", strum.spreadMs);
}

void strumFromJson(const json_t* root, StrumSettings& strum) noexcept {
    getBool(root, "strumEnabled", strum.enabled);
    getInt(root, "strumMode", strum.direction);
    getFloat(root, "strumMs", strum.spreadMs);
}

void outputToJson(json_t* root, const OutputSettings& out) noexcept {
    setInt(root, "forcedChannels", out.forcedChannels);
    setReal(root, "polyFadeSec", out.fadeSec);
    setBool(root, "channelSpreading", out.spreading);
}

void outputFromJson(const json_t* root, OutputSettings& out) noexcept {
    getInt(root, "forcedChannels", out.forcedChannels);
    getFloat(root, "polyFadeSec", out.fadeSec);
    getBool(root, "channelSpreading", out.spreading);
}

void channelsToJson(json_t* root, const ChannelSettings* channels, int count) noexcept {
    for (int i = 0; i < count; ++i) {
        const ChannelSettings& c = channels[i];
        setBool(root, channelKey("everyNoteRise", i), c.everyNote[kRise]);
        setBool(root, channelKey("everyNoteFall", i), c.everyNote[kFall]);
        setBool(root, channelKey("constantTimeRise", i), c.constantTime[kRise]);
        setBool(root, channelKey("constantTimeFall", i), c.constantTime[kFall]);
        setReal(root, channelKey("changeGateSec", i), c.changeGateSec);
        setBool(root, channelKey("depthInSteps", i), c.depthInSteps);
        setBool(root, channelKey("stepsInScale", i), c.stepsInScale);
    }
}

void channelsFromJson(const json_t* root, ChannelSettings* channels, int count) noexcept {
    for (int i = 0; i < count; ++i) {
        ChannelSettings& c = channels[i];
        getBool(root, channelKey("everyNoteRise", i), c.everyNote[kRise]);
        getBool(root, channelKey("everyNoteFall", i), c.everyNote[kFall]);
        getBool(root, channelKey("constantTimeRise", i), c.constantTime[kRise]);
        getBool(root, channelKey("constantTimeFall", i), c.constantTime[kFall]);
        getFloat(root, channelKey("changeGateSec", i), c.changeGateSec);
        getBool(root, channelKey("depthInSteps", i), c.depthInSteps);
        getBool(root, channelKey("stepsInScale", i), c.stepsInScale);
    }
}

void settingsToJson(json_t* root, const QuantaSettings& s, int channels) noexcept {
    quantizerToJson(root, s.quantizer);
    strumToJson(root, s.strum);
    outputToJson(root, s.output);
    channelsToJson(root, s.channels, channels);
}

void settingsFromJson(const json_t* root, QuantaSettings& s, int channels) noexcept {
    quantizerFromJson(root, s.quantizer);
    strumFromJson(root, s.strum);
    outputFromJson(root, s.output);
    channelsFromJson(root, s.channels, channels);
}

void channelNamesToJson(json_t* root, const ChannelNames& names, int count) noexcept {
    json_t* a = json_array();
    for (int c = 0; c < count; ++c) json_array_append_new(a, json_string(names.names[c].c_str()));
    json_object_set_new(root, "channelNames", a);
}

void channelNamesFromJson(const json_t* root, ChannelNames& names, int count) noexcept {
    for (int c = 0; c < count; ++c) {
        const json_t* j = entry(root, "channelNames", c);
        if (j && json_is_string(j)) names.names[c] = json_string_value(j);
    }
}

void channelColorsToJson(json_t* root, const hi::ui::DisplayColors& colors, int count) noexcept {
    json_t* a = json_array();
    json_t* cv = json_array();
    for (int c = 0; c < count; ++c) {
        json_array_append_new(a, json_string(hi::ui::colorPickWord(colors.colors[c])));
        json_array_append_new(cv, json_string(hi::ui::colorPickWord(colors.cvColors[c])));
    }
    json_object_set_new(root, "channelColors", a);
    json_object_set_new(root, "channelCvColors", cv);
}

void channelColorsFromJson(const json_t* root, hi::ui::DisplayColors& colors, int count) noexcept {
    for (int c = 0; c < count; ++c) {
        hi::ui::colorPickFromWord(json_string_value(entry(root, "channelColors", c)), hi::ui::kChannelColorPicks, colors.colors[c]);
        hi::ui::colorPickFromWord(json_string_value(entry(root, "channelCvColors", c)), hi::ui::kChannelCvPicks, colors.cvColors[c]);
    }
}

void tuningToJson(json_t* root, const TuningSettings& t) noexcept {
    setInt(root, "tuningMode", t.tuningMode);
    setInt(root, "edo", t.edo);
    setInt(root, "nonOctaveSteps", t.nonOctaveSteps);
    setReal(root, "nonOctavePeriodOct", t.nonOctavePeriodOct);
    // An unequal tuning's notes in cents, which reals keep exactly, its period and its name
    if (t.tuningMode == kTuningUnequal) {
        json_t* notes = json_array();
        for (double cents : t.unequal.offsets) json_array_append_new(notes, json_real(cents));
        json_object_set_new(root, "unequalNotes", notes);
        setReal(root, "unequalPeriodCents", t.unequal.periodCents);
        json_object_set_new(root, "unequalName", json_string(t.unequal.name.c_str()));
    }
    setInt(root, "rootNote", t.rootNote);
    if (!t.mask.empty()) {
        json_t* mask = json_array();
        for (uint8_t on : t.mask) json_array_append_new(mask, json_integer(on));
        json_object_set_new(root, "customMaskGeneric", mask);
    }
    setInt(root, "scaleIndex", t.scaleIndex);
    // The reference pitch as its note and its Hz, never its row, so reordering the menu's rows moves no patch
    setInt(root, "referenceNote", t.reference.note);
    setReal(root, "referenceHz", t.reference.hz);
}

void tuningFromJson(const json_t* root, TuningSettings& t) noexcept {
    getInt(root, "tuningMode", t.tuningMode);
    getInt(root, "edo", t.edo);
    getInt(root, "nonOctaveSteps", t.nonOctaveSteps);
    getFloat(root, "nonOctavePeriodOct", t.nonOctavePeriodOct);
    // An unequal tuning
    const json_t* notes = json_object_get(root, "unequalNotes");
    if (notes && json_is_array(notes)) {
        t.unequal.offsets.clear();
        for (size_t i = 0; i < json_array_size(notes); ++i) t.unequal.offsets.push_back(json_number_value(json_array_get(notes, i)));
    }
    const json_t* period = json_object_get(root, "unequalPeriodCents");
    if (period && json_is_number(period)) t.unequal.periodCents = json_number_value(period);
    const json_t* name = json_object_get(root, "unequalName");
    if (name && json_is_string(name)) t.unequal.name = json_string_value(name);
    getInt(root, "rootNote", t.rootNote);
    // The scale, one entry per step, on or off
    const json_t* mask = json_object_get(root, "customMaskGeneric");
    if (mask && json_is_array(mask)) {
        t.mask.resize(json_array_size(mask));
        for (size_t i = 0; i < t.mask.size(); ++i) t.mask[i] = json_integer_value(json_array_get(mask, i)) ? 1 : 0;
    }
    getInt(root, "scaleIndex", t.scaleIndex);
    // The reference pitch: a note of the 12, and a frequency above 0
    int note = t.reference.note;
    getInt(root, "referenceNote", note);
    if (note >= 0 && note < 12) t.reference.note = note;
    const json_t* hz = json_object_get(root, "referenceHz");
    if (hz && json_is_number(hz) && json_number_value(hz) > 0.0) t.reference.hz = json_number_value(hz);
}

// The words "presetFolder" saves each folder as.
static const char* const kPresetFolderWords[] = {"user", "factory"};

void presetToJson(json_t* root, const PresetPick& pick) noexcept {
    if (pick.folder != kUserPresets && pick.folder != kFactoryPresets) return;
    json_object_set_new(root, "presetFolder", json_string(kPresetFolderWords[pick.folder]));
    json_object_set_new(root, "presetFile", json_string(pick.file.c_str()));
    char print[17];
    std::snprintf(print, sizeof print, "%016llx", (unsigned long long)pick.fingerprint);
    json_object_set_new(root, "presetFingerprint", json_string(print));
}

void presetFromJson(const json_t* root, PresetPick& pick) noexcept {
    const json_t* folder = json_object_get(root, "presetFolder");
    const json_t* file = json_object_get(root, "presetFile");
    if (!folder || !json_is_string(folder) || !file || !json_is_string(file)) return;
    for (int f = kUserPresets; f <= kFactoryPresets; ++f) {
        if (std::string(json_string_value(folder)) != kPresetFolderWords[f]) continue;
        pick.folder = f;
        pick.file = json_string_value(file);
        const json_t* print = json_object_get(root, "presetFingerprint");
        if (print && json_is_string(print) && std::strlen(json_string_value(print)) == 16)
            pick.fingerprint = std::strtoull(json_string_value(print), nullptr, 16);
    }
}

void panelThemeToJson(json_t* root, hi::ui::Theme pick) noexcept {
    json_object_set_new(root, "themeColor", json_string(hi::ui::themeColorWord(pick.color)));
    json_object_set_new(root, "themeMode", json_string(hi::ui::themeModeWord(pick.mode)));
}

void panelThemeFromJson(const json_t* root, hi::ui::Theme& pick) noexcept {
    hi::ui::themeColorFromWord(json_string_value(json_object_get(root, "themeColor")), pick.color);
    hi::ui::themeModeFromWord(json_string_value(json_object_get(root, "themeMode")), pick.mode);
}

void displayColorsToJson(json_t* root, const hi::ui::GlobalColors& colors) noexcept {
    json_object_set_new(root, "displayColor", json_string(hi::ui::colorPickWord(colors.display)));
    json_object_set_new(root, "displayChannelsColor", json_string(hi::ui::colorPickWord(colors.channels)));
    json_object_set_new(root, "displayCvColor", json_string(hi::ui::colorPickWord(colors.cv)));
}

void displayColorsFromJson(const json_t* root, hi::ui::GlobalColors& colors) noexcept {
    hi::ui::colorPickFromWord(json_string_value(json_object_get(root, "displayColor")), hi::ui::kGlobalDisplayPicks, colors.display);
    hi::ui::colorPickFromWord(json_string_value(json_object_get(root, "displayChannelsColor")), hi::ui::kGlobalChannelPicks, colors.channels);
    hi::ui::colorPickFromWord(json_string_value(json_object_get(root, "displayCvColor")), hi::ui::kGlobalCvPicks, colors.cv);
}

void outputUnitsToJson(json_t* root, hi::ui::OutputUnits units) noexcept {
    json_object_set_new(root, "outputUnits", json_string(hi::ui::outputUnitsWord(units)));
}

void outputUnitsFromJson(const json_t* root, hi::ui::OutputUnits& units) noexcept {
    hi::ui::outputUnitsFromWord(json_string_value(json_object_get(root, "outputUnits")), units);
}

void panelWidthToJson(json_t* root, int hp) noexcept {
    json_object_set_new(root, "width", json_integer(hp));
}

void panelWidthFromJson(const json_t* root, int& hp) noexcept {
    const json_t* width = json_object_get(root, "width");
    if (width && json_is_integer(width) && json_integer_value(width) >= 1) hp = (int)json_integer_value(width);
}

void defaultThemeToJson(json_t* settings, hi::ui::Theme theme) noexcept {
    json_object_set_new(settings, "defaultThemeColor", json_string(hi::ui::themeColorWord(theme.color)));
    json_object_set_new(settings, "defaultThemeMode", json_string(hi::ui::themeModeWord(theme.mode)));
}

void defaultThemeFromJson(const json_t* settings, hi::ui::Theme& theme) noexcept {
    hi::ui::Theme read;
    if (hi::ui::themeColorFromWord(json_string_value(json_object_get(settings, "defaultThemeColor")), read.color) &&
        read.color != hi::ui::ThemeColor::Default)
        theme.color = read.color;
    if (hi::ui::themeModeFromWord(json_string_value(json_object_get(settings, "defaultThemeMode")), read.mode) &&
        read.mode != hi::ui::ThemeMode::Default)
        theme.mode = read.mode;
}

void dropNonPresetKeys(json_t* data) noexcept {
    for (const char* key : {"presetFolder", "presetFile", "presetFingerprint", "themeColor", "themeMode", "displayColor",
                            "displayChannelsColor", "displayCvColor", "outputUnits"})
        json_object_del(data, key);
}

uint64_t presetFingerprint(const json_t* module) noexcept {
    json_t* held = json_object();
    const json_t* params = json_object_get(module, "params");
    if (params) json_object_set_new(held, "params", json_deep_copy(params));
    const json_t* data = json_object_get(module, "data");
    if (data) {
        json_t* kept = json_deep_copy(data);
        dropNonPresetKeys(kept);
        json_object_set_new(held, "data", kept);
    }
    char* text = json_dumps(held, JSON_COMPACT | JSON_SORT_KEYS);
    json_decref(held);
    uint64_t hash = 14695981039346656037ULL;              // FNV-1a's 64-bit offset basis
    for (const char* c = text; c && *c; ++c) {
        hash ^= (unsigned char)*c;
        hash *= 1099511628211ULL;                          // and its prime
    }
    std::free(text);
    return hash;
}

}} // namespace hi::dsp
