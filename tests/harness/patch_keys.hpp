// Every key PolyQuanta's patch holds, by the name dataToJson writes it under, with the value it writes there read
// from the module's settings and tuning, in the JSON type it writes. module_check saves and loads patches against
// this table, so a key that changes its name, its type or the setting it holds fails there, even when saving and
// loading change together. Its key names and JSON types change only when a patch's format does; the fields it reads
// follow the settings'.
#pragma once
#include "harness_common.hpp"
#include <functional>
#include <string>
#include <vector>

namespace patchkeys {

// One key and the value the module's settings give it: a new JSON reference, or nullptr when the module doesn't
// write the key in its current state.
struct PatchKey {
    std::string name;
    std::function<json_t*(const PolyQuanta&)> value;
};

// Each channel's value of one of its settings, as an array of 16.
template <typename Value>
json_t* perChannel(const PolyQuanta& m, Value (*value)(const hi::dsp::ChannelSettings&)) {
    json_t* a = json_array();
    for (int i = 0; i < hi::dsp::kChannelCount; ++i) json_array_append_new(a, value(m.settings.channels[i]));
    return a;
}

// The keys in the order dataToJson writes them.
inline std::vector<PatchKey> patchKeys() {
    typedef const PolyQuanta& M;
    typedef const hi::dsp::ChannelSettings& C;
    std::vector<PatchKey> keys;
    auto add = [&keys](const std::string& name, std::function<json_t*(M)> value) { keys.push_back(PatchKey{name, value}); };
    auto channel = [](const char* name, int i) { return std::string(name) + std::to_string(i + 1); };

    // Channels, output and range
    add("forcedChannels", [](M m) { return json_integer(m.settings.output.forcedChannels); });
    add("polyFadeSec", [](M m) { return json_real(m.settings.output.fadeSec); });
    add("softClipOut", [](M m) { return json_boolean(m.settings.output.softClip); });
    add("clipVppIndex", [](M m) { return json_integer(m.settings.output.rangeVppIndex); });
    add("rangeMode", [](M m) { return json_integer(m.settings.output.rangeMode); });

    // The Global slew and offset knobs: each one's mode, its two banks, and whether each mode applies in the other
    add("globalSlewMode", [](M m) { return json_boolean(m.settings.globals.slew.mode); });
    add("globalSlewBank0", [](M m) { return json_real(m.settings.globals.slew.a); });
    add("globalSlewBank1", [](M m) { return json_real(m.settings.globals.slew.b); });
    add("globalOffsetMode", [](M m) { return json_boolean(m.settings.globals.offset.mode); });
    add("globalOffsetBank0", [](M m) { return json_real(m.settings.globals.offset.a); });
    add("globalOffsetBank1", [](M m) { return json_real(m.settings.globals.offset.b); });
    add("attenuverterAlwaysOn", [](M m) { return json_boolean(m.settings.globals.attenuverterAlwaysOn); });
    add("slewAddAlwaysOn", [](M m) { return json_boolean(m.settings.globals.slewAddAlwaysOn); });
    add("globalOffsetAlwaysOn", [](M m) { return json_boolean(m.settings.globals.globalOffsetAlwaysOn); });
    add("rangeOffsetAlwaysOn", [](M m) { return json_boolean(m.settings.globals.rangeOffsetAlwaysOn); });

    // The quantizer
    add("quantizerPos", [](M m) { return json_integer(m.settings.quantizer.position); });
    add("quantStrength", [](M m) { return json_real(m.settings.quantizer.strength); });
    add("quantRoundMode", [](M m) { return json_integer(m.settings.quantizer.roundMode); });
    add("stickinessCents", [](M m) { return json_real(m.settings.quantizer.stickinessCents); });

    // Strum
    add("strumEnabled", [](M m) { return json_boolean(m.settings.strum.enabled); });
    add("strumMode", [](M m) { return json_integer(m.settings.strum.direction); });
    add("strumMs", [](M m) { return json_real(m.settings.strum.spreadMs); });

    // Randomize's Auto and Sync, and the time knob's value in each mode
    add("rndAutoEnabled", [](M m) { return json_boolean(m.settings.randomizeTiming.autoOn); });
    add("rndSyncMode", [](M m) { return json_boolean(m.settings.randomizeTiming.sync); });
    add("rndTimeRawFree", [](M m) { return json_real(m.settings.randomizeTiming.timeFree); });
    add("rndTimeRawSync", [](M m) { return json_real(m.settings.randomizeTiming.timeSync); });

    // Each channel: its quantize strength, period shift, detune, vibrato and slew options under their own keys, its scale
    // in an array, and its slew as a mask with the channel's bit set when it's off
    for (int i = 0; i < hi::dsp::kChannelCount; ++i) {
        add(channel("quantStrength", i), [i](M m) { return json_real(m.settings.channels[i].quantizeStrength); });
        add(channel("periodShift", i), [i](M m) { return json_integer(m.settings.channels[i].periodShift); });
        add(channel("detuneCents", i), [i](M m) { return json_real(m.settings.channels[i].detuneCents); });
        add(channel("vibratoOn", i), [i](M m) { return json_boolean(m.settings.channels[i].vibrato.on); });
        add(channel("vibratoRateHz", i), [i](M m) { return json_real(m.settings.channels[i].vibrato.rateHz); });
        add(channel("vibratoDepthCents", i), [i](M m) { return json_real(m.settings.channels[i].vibrato.depthCents); });
        add(channel("vibratoDelaySec", i), [i](M m) { return json_real(m.settings.channels[i].vibrato.delaySec); });
        add(channel("everyNote", i), [i](M m) { return json_boolean(m.settings.channels[i].everyNote); });
        add(channel("constantTime", i), [i](M m) { return json_boolean(m.settings.channels[i].constantTime); });
    }
    add("preScale", [](M m) { return perChannel(m, +[](C c) { return json_real(c.preScale); }); });
    add("slewDisabledMask", [](M m) -> json_t* {
        int mask = 0;
        for (int i = 0; i < hi::dsp::kChannelCount; ++i) if (!m.settings.channels[i].slew) mask |= 1 << i;
        return json_integer(mask);
    });

    // Each knob's Randomize section, each field of each kind an array with an entry per knob: the slews' and the
    // offsets' 16, an offset's range in periods of the tuning, and the shapes' rise then fall
    struct Kind { const char* name; const char* unit; const hi::dsp::KnobRandomize* (*knobs)(M); int count; };
    const Kind kinds[] = {
        {"rndSlew", "", [](M m) -> const hi::dsp::KnobRandomize* { return m.knobRandomize.slews; }, hi::dsp::kChannelCount},
        {"rndOffset", "Periods", [](M m) -> const hi::dsp::KnobRandomize* { return m.knobRandomize.offsets; }, hi::dsp::kChannelCount},
        {"rndShape", "", [](M m) -> const hi::dsp::KnobRandomize* { return m.knobRandomize.shapes; }, hi::dsp::kShapeCount},
    };
    for (const Kind& k : kinds) {
        auto field = [&add, k](const std::string& name, json_t* (*value)(const hi::dsp::KnobRandomize&)) {
            add(name, [k, value](M m) {
                json_t* a = json_array();
                for (int i = 0; i < k.count; ++i) json_array_append_new(a, value(k.knobs(m)[i]));
                return a;
            });
        };
        field(std::string(k.name) + "On", [](const hi::dsp::KnobRandomize& r) { return json_boolean(r.on); });
        field(std::string(k.name) + "Amount", [](const hi::dsp::KnobRandomize& r) { return json_real(r.amount); });
        field(std::string(k.name) + "Chance", [](const hi::dsp::KnobRandomize& r) { return json_real(r.chance); });
        field(std::string(k.name) + "Min" + k.unit, [](const hi::dsp::KnobRandomize& r) { return json_real(r.min); });
        field(std::string(k.name) + "Max" + k.unit, [](const hi::dsp::KnobRandomize& r) { return json_real(r.max); });
    }

    // The tuning; an unequal tuning's notes, period and name only while one plays, and the scale only once one is set
    // (Patches hold their tunings)
    add("tuningMode", [](M m) { return json_integer(m.tuning.settings().tuningMode); });
    add("edo", [](M m) { return json_integer(m.tuning.settings().edo); });
    add("nonOctaveSteps", [](M m) { return json_integer(m.tuning.settings().nonOctaveSteps); });
    add("nonOctavePeriodOct", [](M m) { return json_real(m.tuning.settings().nonOctavePeriodOct); });
    add("unequalNotes", [](M m) -> json_t* {
        if (m.tuning.settings().tuningMode != hi::dsp::kTuningUnequal) return nullptr;
        json_t* a = json_array();
        for (double cents : m.tuning.settings().unequal.offsets) json_array_append_new(a, json_real(cents));
        return a;
    });
    add("unequalPeriodCents", [](M m) -> json_t* {
        const hi::dsp::TuningSettings& t = m.tuning.settings();
        return t.tuningMode == hi::dsp::kTuningUnequal ? json_real(t.unequal.periodCents) : nullptr;
    });
    add("unequalName", [](M m) -> json_t* {
        const hi::dsp::TuningSettings& t = m.tuning.settings();
        return t.tuningMode == hi::dsp::kTuningUnequal ? json_string(t.unequal.name.c_str()) : nullptr;
    });
    add("rootNote", [](M m) { return json_integer(m.tuning.settings().rootNote); });
    add("customMaskGeneric", [](M m) -> json_t* {
        if (m.tuning.settings().mask.empty()) return nullptr;
        json_t* a = json_array();
        for (uint8_t on : m.tuning.settings().mask) json_array_append_new(a, json_integer(on));
        return a;
    });
    add("scaleIndex", [](M m) { return json_integer(m.tuning.settings().scaleIndex); });
    return keys;
}

} // namespace patchkeys
