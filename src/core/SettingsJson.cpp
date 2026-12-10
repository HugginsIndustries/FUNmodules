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

// A dual-mode knob's mode and its two banks.
void bankToJson(json_t* root, const char* name, const DualBank& bank) {
    setBool(root, std::string(name) + "Mode", bank.mode);
    setReal(root, std::string(name) + "Bank0", bank.a);
    setReal(root, std::string(name) + "Bank1", bank.b);
}
void bankFromJson(const json_t* root, const char* name, DualBank& bank) {
    getBool(root, std::string(name) + "Mode", bank.mode);
    getFloat(root, std::string(name) + "Bank0", bank.a);
    getFloat(root, std::string(name) + "Bank1", bank.b);
}

// A kind of knob's Randomize sections, `count` of them, under `name` and each field's name, the range's with `unit`
// after it: "rndSlew" gives "rndSlewOn", "rndSlewAmount", "rndSlewChance", "rndSlewMin" and "rndSlewMax", each an
// array with an entry per knob, and "rndOffset" with "Periods" gives "rndOffsetMinPeriods" and "rndOffsetMaxPeriods".
void knobsToJson(json_t* root, const char* name, const char* unit, const KnobRandomize* knobs, int count) {
    json_t* on = json_array();
    json_t* amount = json_array();
    json_t* chance = json_array();
    json_t* min = json_array();
    json_t* max = json_array();
    for (int i = 0; i < count; ++i) {
        json_array_append_new(on, json_boolean(knobs[i].on));
        json_array_append_new(amount, json_real(knobs[i].amount));
        json_array_append_new(chance, json_real(knobs[i].chance));
        json_array_append_new(min, json_real(knobs[i].min));
        json_array_append_new(max, json_real(knobs[i].max));
    }
    json_object_set_new(root, (std::string(name) + "On").c_str(), on);
    json_object_set_new(root, (std::string(name) + "Amount").c_str(), amount);
    json_object_set_new(root, (std::string(name) + "Chance").c_str(), chance);
    json_object_set_new(root, (std::string(name) + "Min" + unit).c_str(), min);
    json_object_set_new(root, (std::string(name) + "Max" + unit).c_str(), max);
}

// Entry i of the array `key`, or nullptr when the patch lacks the key or the entry.
const json_t* entry(const json_t* root, const std::string& key, int i) {
    const json_t* a = json_object_get(root, key.c_str());
    return (a && json_is_array(a) && (size_t)i < json_array_size(a)) ? json_array_get(a, (size_t)i) : nullptr;
}
void getBoolEntry(const json_t* root, const std::string& key, int i, bool& dst) {
    const json_t* j = entry(root, key, i);
    if (j && json_is_boolean(j)) dst = json_is_true(j);
}
void getFloatEntry(const json_t* root, const std::string& key, int i, float& dst) {
    const json_t* j = entry(root, key, i);
    if (j && json_is_number(j)) dst = (float)json_number_value(j);
}

void knobsFromJson(const json_t* root, const char* name, const char* unit, KnobRandomize* knobs, int count) {
    const std::string n(name);
    for (int i = 0; i < count; ++i) {
        getBoolEntry(root, n + "On", i, knobs[i].on);
        getFloatEntry(root, n + "Amount", i, knobs[i].amount);
        getFloatEntry(root, n + "Chance", i, knobs[i].chance);
        getFloatEntry(root, n + "Min" + unit, i, knobs[i].min);
        getFloatEntry(root, n + "Max" + unit, i, knobs[i].max);
    }
}

} // namespace

void quantizerToJson(json_t* root, const QuantizerSettings& q) noexcept {
    setInt(root, "quantizerPos", q.position);
    setReal(root, "quantStrength", q.strength);
    setInt(root, "quantRoundMode", q.roundMode);
    setReal(root, "stickinessCents", q.stickinessCents);
}

void quantizerFromJson(const json_t* root, QuantizerSettings& q) noexcept {
    getInt(root, "quantizerPos", q.position);
    getFloat(root, "quantStrength", q.strength);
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
    setBool(root, "softClipOut", out.softClip);
    setInt(root, "clipVppIndex", out.rangeVppIndex);
    setInt(root, "rangeMode", out.rangeMode);
}

void outputFromJson(const json_t* root, OutputSettings& out) noexcept {
    getInt(root, "forcedChannels", out.forcedChannels);
    getFloat(root, "polyFadeSec", out.fadeSec);
    getBool(root, "softClipOut", out.softClip);
    getInt(root, "clipVppIndex", out.rangeVppIndex);
    getInt(root, "rangeMode", out.rangeMode);
}

void globalsToJson(json_t* root, const GlobalKnobSettings& g) noexcept {
    bankToJson(root, "globalSlew", g.slew);
    bankToJson(root, "globalOffset", g.offset);
    setBool(root, "attenuverterAlwaysOn", g.attenuverterAlwaysOn);
    setBool(root, "slewAddAlwaysOn", g.slewAddAlwaysOn);
    setBool(root, "globalOffsetAlwaysOn", g.globalOffsetAlwaysOn);
    setBool(root, "rangeOffsetAlwaysOn", g.rangeOffsetAlwaysOn);
}

void globalsFromJson(const json_t* root, GlobalKnobSettings& g) noexcept {
    bankFromJson(root, "globalSlew", g.slew);
    bankFromJson(root, "globalOffset", g.offset);
    getBool(root, "attenuverterAlwaysOn", g.attenuverterAlwaysOn);
    getBool(root, "slewAddAlwaysOn", g.slewAddAlwaysOn);
    getBool(root, "globalOffsetAlwaysOn", g.globalOffsetAlwaysOn);
    getBool(root, "rangeOffsetAlwaysOn", g.rangeOffsetAlwaysOn);
}

void randomizeTimingToJson(json_t* root, const RandomizeTiming& r) noexcept {
    setBool(root, "rndAutoEnabled", r.autoOn);
    setBool(root, "rndSyncMode", r.sync);
    setReal(root, "rndTimeRawFree", r.timeFree);
    setReal(root, "rndTimeRawSync", r.timeSync);
}

void randomizeTimingFromJson(const json_t* root, RandomizeTiming& r) noexcept {
    getBool(root, "rndAutoEnabled", r.autoOn);
    getBool(root, "rndSyncMode", r.sync);
    getFloat(root, "rndTimeRawFree", r.timeFree);
    getFloat(root, "rndTimeRawSync", r.timeSync);
}

void channelsToJson(json_t* root, const ChannelSettings (&channels)[kChannelCount]) noexcept {
    json_t* scales = json_array();
    int slewDisabledMask = 0;
    for (int i = 0; i < kChannelCount; ++i) {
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
void channelsFromJson(const json_t* root, ChannelSettings (&channels)[kChannelCount]) noexcept {
    const json_t* slewMask = json_object_get(root, "slewDisabledMask");
    for (int i = 0; i < kChannelCount; ++i) {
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

void settingsToJson(json_t* root, const QuantaSettings& s) noexcept {
    quantizerToJson(root, s.quantizer);
    strumToJson(root, s.strum);
    outputToJson(root, s.output);
    globalsToJson(root, s.globals);
    randomizeTimingToJson(root, s.randomizeTiming);
    channelsToJson(root, s.channels);
}

void settingsFromJson(const json_t* root, QuantaSettings& s) noexcept {
    quantizerFromJson(root, s.quantizer);
    strumFromJson(root, s.strum);
    outputFromJson(root, s.output);
    globalsFromJson(root, s.globals);
    randomizeTimingFromJson(root, s.randomizeTiming);
    channelsFromJson(root, s.channels);
}

void knobRandomizeToJson(json_t* root, const KnobRandomizeSettings& r) noexcept {
    knobsToJson(root, "rndSlew", "", r.slews, kChannelCount);
    knobsToJson(root, "rndOffset", "Periods", r.offsets, kChannelCount);
    knobsToJson(root, "rndShape", "", r.shapes, kShapeCount);
}

void knobRandomizeFromJson(const json_t* root, KnobRandomizeSettings& r) noexcept {
    knobsFromJson(root, "rndSlew", "", r.slews, kChannelCount);
    knobsFromJson(root, "rndOffset", "Periods", r.offsets, kChannelCount);
    knobsFromJson(root, "rndShape", "", r.shapes, kShapeCount);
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
