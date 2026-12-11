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

// Each channel's value of one of its settings, as an array of the module's 8.
template <typename Value>
json_t* perChannel(const PolyQuanta& m, Value (*value)(const hi::dsp::ChannelSettings&)) {
    json_t* a = json_array();
    for (int i = 0; i < PolyQuanta::kChannels; ++i) json_array_append_new(a, value(m.settings.channels[i]));
    return a;
}

// The keys in the order dataToJson writes them.
inline std::vector<PatchKey> patchKeys() {
    typedef const PolyQuanta& M;
    typedef const hi::dsp::ChannelSettings& C;
    std::vector<PatchKey> keys;
    auto add = [&keys](const std::string& name, std::function<json_t*(M)> value) { keys.push_back(PatchKey{name, value}); };
    auto channel = [](const char* name, int i) { return std::string(name) + std::to_string(i + 1); };

    // The channel count, its fade and channel spreading
    add("forcedChannels", [](M m) { return json_integer(m.settings.output.forcedChannels); });
    add("polyFadeSec", [](M m) { return json_real(m.settings.output.fadeSec); });
    add("channelSpreading", [](M m) { return json_boolean(m.settings.output.spreading); });

    // The quantizer
    add("quantizerPos", [](M m) { return json_integer(m.settings.quantizer.position); });
    add("quantRoundMode", [](M m) { return json_integer(m.settings.quantizer.roundMode); });
    add("stickinessCents", [](M m) { return json_real(m.settings.quantizer.stickinessCents); });

    // Strum
    add("strumEnabled", [](M m) { return json_boolean(m.settings.strum.enabled); });
    add("strumMode", [](M m) { return json_integer(m.settings.strum.direction); });
    add("strumMs", [](M m) { return json_real(m.settings.strum.spreadMs); });

    // Each channel: its quantize strength, period shift, detune, vibrato and slew options under their own keys, its scale
    // in an array, and its slew as a mask with the channel's bit set when it's off
    for (int i = 0; i < PolyQuanta::kChannels; ++i) {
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
        for (int i = 0; i < PolyQuanta::kChannels; ++i) if (!m.settings.channels[i].slew) mask |= 1 << i;
        return json_integer(mask);
    });

    // The channels' names, as an array (Channel names)
    add("channelNames", [](M m) {
        json_t* a = json_array();
        for (int c = 0; c < PolyQuanta::kChannels; ++c) json_array_append_new(a, json_string(m.names.names[c].c_str()));
        return a;
    });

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
