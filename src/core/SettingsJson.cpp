// SettingsJson: each setting's patch key and JSON type. A patch saves booleans as JSON booleans, counts and choices as
// integers, and every other number as a real, which Rack writes with 17 significant digits, so each loads bit for bit.
// A real loads from any number, and a boolean or an integer only from its own type.
#include "SettingsJson.hpp"
#include <cstdint>
#include <string>

namespace hi { namespace dsp {

namespace {

// Channel i's key, such as "qzEnabled1" for channel 0.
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
    setInt(root, "strumType", strum.behavior);
    setInt(root, "strumMode", strum.direction);
    setReal(root, "strumMs", strum.spreadMs);
}

void strumFromJson(const json_t* root, StrumSettings& strum) noexcept {
    getBool(root, "strumEnabled", strum.enabled);
    getInt(root, "strumType", strum.behavior);
    getInt(root, "strumMode", strum.direction);
    getFloat(root, "strumMs", strum.spreadMs);
}

void outputToJson(json_t* root, const OutputSettings& out) noexcept {
    setInt(root, "forcedChannels", out.forcedChannels);
    setReal(root, "polyFadeSec", out.fadeSec);
    setBool(root, "sumToMonoOut", out.sumToMono);
    setBool(root, "avgWhenSumming", out.average);
    setBool(root, "softClipOut", out.softClip);
    setInt(root, "clipVppIndex", out.rangeVppIndex);
    setInt(root, "rangeMode", out.rangeMode);
}

void outputFromJson(const json_t* root, OutputSettings& out) noexcept {
    getInt(root, "forcedChannels", out.forcedChannels);
    getFloat(root, "polyFadeSec", out.fadeSec);
    getBool(root, "sumToMonoOut", out.sumToMono);
    getBool(root, "avgWhenSumming", out.average);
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
    setInt(root, "snapOffsetMode", g.offsetSnap);
}

void globalsFromJson(const json_t* root, GlobalKnobSettings& g) noexcept {
    bankFromJson(root, "globalSlew", g.slew);
    bankFromJson(root, "globalOffset", g.offset);
    getBool(root, "attenuverterAlwaysOn", g.attenuverterAlwaysOn);
    getBool(root, "slewAddAlwaysOn", g.slewAddAlwaysOn);
    getBool(root, "globalOffsetAlwaysOn", g.globalOffsetAlwaysOn);
    getBool(root, "rangeOffsetAlwaysOn", g.rangeOffsetAlwaysOn);
    getInt(root, "snapOffsetMode", g.offsetSnap);
}

void randomizeToJson(json_t* root, const RandomizeSettings& r) noexcept {
    setBool(root, "randSlew", r.slews);
    setBool(root, "randOffset", r.offsets);
    setBool(root, "randShapes", r.shapes);
    for (int i = 0; i < kChannelCount; ++i) {
        setBool(root, channelKey("lockSlew", i), r.lockSlew[i]);
        setBool(root, channelKey("lockOffset", i), r.lockOffset[i]);
        setBool(root, channelKey("allowSlew", i), r.allowSlew[i]);
        setBool(root, channelKey("allowOffset", i), r.allowOffset[i]);
    }
    setBool(root, "lockRiseShape", r.lockRiseShape);
    setBool(root, "lockFallShape", r.lockFallShape);
    setBool(root, "allowRiseShape", r.allowRiseShape);
    setBool(root, "allowFallShape", r.allowFallShape);
    setReal(root, "randMaxPct", r.amount);
    setBool(root, "rndAutoEnabled", r.autoOn);
    setBool(root, "rndSyncMode", r.sync);
    setReal(root, "rndTimeRawFree", r.timeFree);
    setReal(root, "rndTimeRawSync", r.timeSync);
}

void randomizeFromJson(const json_t* root, RandomizeSettings& r) noexcept {
    getBool(root, "randSlew", r.slews);
    getBool(root, "randOffset", r.offsets);
    getBool(root, "randShapes", r.shapes);
    for (int i = 0; i < kChannelCount; ++i) {
        getBool(root, channelKey("lockSlew", i), r.lockSlew[i]);
        getBool(root, channelKey("lockOffset", i), r.lockOffset[i]);
        getBool(root, channelKey("allowSlew", i), r.allowSlew[i]);
        getBool(root, channelKey("allowOffset", i), r.allowOffset[i]);
    }
    getBool(root, "lockRiseShape", r.lockRiseShape);
    getBool(root, "lockFallShape", r.lockFallShape);
    getBool(root, "allowRiseShape", r.allowRiseShape);
    getBool(root, "allowFallShape", r.allowFallShape);
    getFloat(root, "randMaxPct", r.amount);
    getBool(root, "rndAutoEnabled", r.autoOn);
    getBool(root, "rndSyncMode", r.sync);
    getFloat(root, "rndTimeRawFree", r.timeFree);
    getFloat(root, "rndTimeRawSync", r.timeSync);
}

void channelsToJson(json_t* root, const ChannelSettings (&channels)[kChannelCount]) noexcept {
    json_t* snaps = json_array();
    json_t* scales = json_array();
    json_t* offsets = json_array();
    int slewDisabledMask = 0;
    for (int i = 0; i < kChannelCount; ++i) {
        const ChannelSettings& c = channels[i];
        setBool(root, channelKey("qzEnabled", i), c.quantize);
        setInt(root, channelKey("periodShift", i), c.periodShift);
        json_array_append_new(snaps, json_integer(c.offsetSnap));
        json_array_append_new(scales, json_real(c.preScale));
        json_array_append_new(offsets, json_real(c.preOffset));
        if (!c.slew) slewDisabledMask |= 1 << i;
    }
    json_object_set_new(root, "snapOffsetModeCh", snaps);
    json_object_set_new(root, "preScale", scales);
    json_object_set_new(root, "preOffset", offsets);
    setInt(root, "slewDisabledMask", slewDisabledMask);
}

// An array's entries load in channel order, an offset unit's only from a whole array of 16.
void channelsFromJson(const json_t* root, ChannelSettings (&channels)[kChannelCount]) noexcept {
    const json_t* snaps = json_object_get(root, "snapOffsetModeCh");
    const bool snapsWhole = snaps && json_is_array(snaps) && json_array_size(snaps) == (size_t)kChannelCount;
    const json_t* scales = json_object_get(root, "preScale");
    const json_t* offsets = json_object_get(root, "preOffset");
    const json_t* slewMask = json_object_get(root, "slewDisabledMask");
    for (int i = 0; i < kChannelCount; ++i) {
        ChannelSettings& c = channels[i];
        getBool(root, channelKey("qzEnabled", i), c.quantize);
        getInt(root, channelKey("periodShift", i), c.periodShift);
        if (snapsWhole) {
            const json_t* v = json_array_get(snaps, (size_t)i);
            if (json_is_integer(v)) c.offsetSnap = (int)json_integer_value(v);
        }
        if (scales && json_is_array(scales) && (size_t)i < json_array_size(scales)) {
            const json_t* v = json_array_get(scales, (size_t)i);
            if (json_is_number(v)) c.preScale = (float)json_number_value(v);
        }
        if (offsets && json_is_array(offsets) && (size_t)i < json_array_size(offsets)) {
            const json_t* v = json_array_get(offsets, (size_t)i);
            if (json_is_number(v)) c.preOffset = (float)json_number_value(v);
        }
        if (slewMask && json_is_integer(slewMask)) c.slew = !((json_integer_value(slewMask) >> i) & 1);
    }
}

void settingsToJson(json_t* root, const QuantaSettings& s) noexcept {
    quantizerToJson(root, s.quantizer);
    strumToJson(root, s.strum);
    outputToJson(root, s.output);
    globalsToJson(root, s.globals);
    randomizeToJson(root, s.randomize);
    channelsToJson(root, s.channels);
}

void settingsFromJson(const json_t* root, QuantaSettings& s) noexcept {
    quantizerFromJson(root, s.quantizer);
    strumFromJson(root, s.strum);
    outputFromJson(root, s.output);
    globalsFromJson(root, s.globals);
    randomizeFromJson(root, s.randomize);
    channelsFromJson(root, s.channels);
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
