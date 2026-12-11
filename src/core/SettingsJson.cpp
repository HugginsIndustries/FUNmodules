// SettingsJson: each setting's patch key and JSON type. A patch saves booleans as JSON booleans, counts and choices as
// integers, and every other number as a real, which Rack writes with 17 significant digits, so each loads bit for bit.
// A real loads from any number, and a boolean or an integer only from its own type.
#include "SettingsJson.hpp"
#include <cstdint>
#include <string>

namespace hi { namespace dsp {

namespace {

// Channel i's key, such as "quantStrength1" for channel 0.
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
void getFloatEntry(const json_t* root, const std::string& key, int i, float& dst) {
    const json_t* j = entry(root, key, i);
    if (j && json_is_number(j)) dst = (float)json_number_value(j);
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
    json_t* scales = json_array();
    int slewDisabledMask = 0;
    for (int i = 0; i < count; ++i) {
        const ChannelSettings& c = channels[i];
        setReal(root, channelKey("quantStrength", i), c.quantizeStrength);
        setInt(root, channelKey("periodShift", i), c.periodShift);
        setReal(root, channelKey("detuneCents", i), c.detuneCents);
        setBool(root, channelKey("vibratoOn", i), c.vibrato.on);
        setReal(root, channelKey("vibratoRateHz", i), c.vibrato.rateHz);
        setReal(root, channelKey("vibratoDepthCents", i), c.vibrato.depthCents);
        setReal(root, channelKey("vibratoDelaySec", i), c.vibrato.delaySec);
        setBool(root, channelKey("everyNote", i), c.everyNote);
        setBool(root, channelKey("constantTime", i), c.constantTime);
        json_array_append_new(scales, json_real(c.preScale));
        if (!c.slew) slewDisabledMask |= 1 << i;
    }
    json_object_set_new(root, "preScale", scales);
    setInt(root, "slewDisabledMask", slewDisabledMask);
}

// An array's entries load in channel order.
void channelsFromJson(const json_t* root, ChannelSettings* channels, int count) noexcept {
    const json_t* slewMask = json_object_get(root, "slewDisabledMask");
    for (int i = 0; i < count; ++i) {
        ChannelSettings& c = channels[i];
        getFloat(root, channelKey("quantStrength", i), c.quantizeStrength);
        getInt(root, channelKey("periodShift", i), c.periodShift);
        getFloat(root, channelKey("detuneCents", i), c.detuneCents);
        getBool(root, channelKey("vibratoOn", i), c.vibrato.on);
        getFloat(root, channelKey("vibratoRateHz", i), c.vibrato.rateHz);
        getFloat(root, channelKey("vibratoDepthCents", i), c.vibrato.depthCents);
        getFloat(root, channelKey("vibratoDelaySec", i), c.vibrato.delaySec);
        getBool(root, channelKey("everyNote", i), c.everyNote);
        getBool(root, channelKey("constantTime", i), c.constantTime);
        getFloatEntry(root, "preScale", i, c.preScale);
        if (slewMask && json_is_integer(slewMask)) c.slew = !((json_integer_value(slewMask) >> i) & 1);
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
}

}} // namespace hi::dsp
