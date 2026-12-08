// Every key PolyQuanta's patch holds, by the name dataToJson writes it under, with the value it writes there read
// from the module's own fields, in the JSON type it writes. module_check saves and loads patches against this table,
// so a key that changes its name, its type or the setting it holds fails there, even when saving and loading change
// together. Its key names and JSON types change only when a patch's format does; the fields it reads follow the
// module's.
#pragma once
#include "harness_common.hpp"
#include <functional>
#include <string>
#include <vector>

namespace patchkeys {

// One key and the value the module's fields give it: a new JSON reference, or nullptr when the module doesn't
// write the key in its current state.
struct PatchKey {
    std::string name;
    std::function<json_t*(const PolyQuanta&)> value;
};

inline json_t* ints16(const int* v) {
    json_t* a = json_array();
    for (int i = 0; i < 16; ++i) json_array_append_new(a, json_integer(v[i]));
    return a;
}

inline json_t* reals16(const float* v) {
    json_t* a = json_array();
    for (int i = 0; i < 16; ++i) json_array_append_new(a, json_real(v[i]));
    return a;
}

// The keys in the order dataToJson writes them.
inline std::vector<PatchKey> patchKeys() {
    typedef const PolyQuanta& M;
    std::vector<PatchKey> keys;
    auto add = [&keys](const std::string& name, std::function<json_t*(M)> value) { keys.push_back(PatchKey{name, value}); };
    auto channel = [](const char* name, int i) { return std::string(name) + std::to_string(i + 1); };

    // Channels, output and range
    add("forcedChannels", [](M m) { return json_integer(m.forcedChannels); });
    add("sumToMonoOut", [](M m) { return json_boolean(m.sumToMonoOut); });
    add("avgWhenSumming", [](M m) { return json_boolean(m.avgWhenSumming); });
    add("pitchSafeGlide", [](M m) { return json_boolean(m.pitchSafeGlide); });
    add("softClipOut", [](M m) { return json_boolean(m.softClipOut); });
    add("clipVppIndex", [](M m) { return json_integer(m.clipVppIndex); });
    add("rangeMode", [](M m) { return json_integer(m.rangeMode); });

    // The offset knobs' units: the Global offset knob's, and each channel's as an array
    add("snapOffsetMode", [](M m) { return json_integer(m.snapOffsetMode); });
    add("snapOffsetModeCh", [](M m) { return ints16(m.snapOffsetModeCh); });

    // The Global slew and offset knobs: each one's mode, its two banks, and whether each mode applies in the other
    add("globalSlewMode", [](M m) { return json_boolean(m.gSlew.mode); });
    add("globalSlewBank0", [](M m) { return json_real(m.gSlew.a); });
    add("globalSlewBank1", [](M m) { return json_real(m.gSlew.b); });
    add("globalOffsetMode", [](M m) { return json_boolean(m.gOffset.mode); });
    add("globalOffsetBank0", [](M m) { return json_real(m.gOffset.a); });
    add("globalOffsetBank1", [](M m) { return json_real(m.gOffset.b); });
    add("attenuverterAlwaysOn", [](M m) { return json_boolean(m.attenuverterAlwaysOn); });
    add("slewAddAlwaysOn", [](M m) { return json_boolean(m.slewAddAlwaysOn); });
    add("globalOffsetAlwaysOn", [](M m) { return json_boolean(m.globalOffsetAlwaysOn); });
    add("rangeOffsetAlwaysOn", [](M m) { return json_boolean(m.rangeOffsetAlwaysOn); });

    // Strum
    add("strumEnabled", [](M m) { return json_boolean(m.strumEnabled); });
    add("strumMode", [](M m) { return json_integer(m.strumMode); });
    add("strumType", [](M m) { return json_integer(m.strumType); });
    add("strumMs", [](M m) { return json_real(m.strumMs); });

    // Randomize: its scope, amount, Auto and Sync, and the time knob's value in each mode
    add("randSlew", [](M m) { return json_boolean(m.randSlew); });
    add("randOffset", [](M m) { return json_boolean(m.randOffset); });
    add("randShapes", [](M m) { return json_boolean(m.randShapes); });
    add("randMaxPct", [](M m) { return json_real(m.randMaxPct); });
    add("rndAutoEnabled", [](M m) { return json_boolean(m.rndAutoEnabled); });
    add("rndSyncMode", [](M m) { return json_boolean(m.rndSyncMode); });
    add("rndTimeRawFree", [](M m) { return json_real(m.rndTimeRawFree); });
    add("rndTimeRawSync", [](M m) { return json_real(m.rndTimeRawSync); });

    // The quantizer and the tuning; an unequal tuning's notes, period and name only while one plays, and the scale
    // only once one is set (Patches hold their tunings)
    add("quantStrength", [](M m) { return json_real(m.quantStrength); });
    add("quantRoundMode", [](M m) { return json_integer(m.quantRoundMode); });
    add("stickinessCents", [](M m) { return json_real(m.stickinessCents); });
    add("edo", [](M m) { return json_integer(m.edo); });
    add("tuningMode", [](M m) { return json_integer(m.tuningMode); });
    add("nonOctaveSteps", [](M m) { return json_integer(m.nonOctaveSteps); });
    add("nonOctavePeriodOct", [](M m) { return json_real(m.nonOctavePeriodOct); });
    add("unequalNotes", [](M m) -> json_t* {
        if (m.tuningMode != hi::dsp::kTuningUnequal) return nullptr;
        json_t* a = json_array();
        for (double cents : m.unequalTuning.offsets) json_array_append_new(a, json_real(cents));
        return a;
    });
    add("unequalPeriodCents", [](M m) -> json_t* {
        return m.tuningMode == hi::dsp::kTuningUnequal ? json_real(m.unequalTuning.periodCents) : nullptr;
    });
    add("unequalName", [](M m) -> json_t* {
        return m.tuningMode == hi::dsp::kTuningUnequal ? json_string(m.unequalTuning.name.c_str()) : nullptr;
    });
    add("customMaskGeneric", [](M m) -> json_t* {
        if (m.customMaskGeneric.empty()) return nullptr;
        json_t* a = json_array();
        for (uint8_t on : m.customMaskGeneric) json_array_append_new(a, json_integer(on));
        return a;
    });
    for (int i = 0; i < 16; ++i) {
        add(channel("qzEnabled", i), [i](M m) { return json_boolean(m.qzEnabled[i]); });
        add(channel("periodShift", i), [i](M m) { return json_integer(m.periodShift[i]); });
    }
    add("rootNote", [](M m) { return json_integer(m.rootNote); });
    add("scaleIndex", [](M m) { return json_integer(m.scaleIndex); });

    // Randomize's locks, which apply while its scope is on, and allows, which apply while it is off
    for (int i = 0; i < 16; ++i) {
        add(channel("lockSlew", i), [i](M m) { return json_boolean(m.lockSlew[i]); });
        add(channel("lockOffset", i), [i](M m) { return json_boolean(m.lockOffset[i]); });
        add(channel("allowSlew", i), [i](M m) { return json_boolean(m.allowSlew[i]); });
        add(channel("allowOffset", i), [i](M m) { return json_boolean(m.allowOffset[i]); });
    }
    add("lockRiseShape", [](M m) { return json_boolean(m.lockRiseShape); });
    add("lockFallShape", [](M m) { return json_boolean(m.lockFallShape); });
    add("allowRiseShape", [](M m) { return json_boolean(m.allowRiseShape); });
    add("allowFallShape", [](M m) { return json_boolean(m.allowFallShape); });

    // Each channel's slew as a mask with a channel's bit set when its slew is off, and its pre-range scale and offset
    add("slewDisabledMask", [](M m) -> json_t* {
        int mask = 0;
        for (int i = 0; i < 16; ++i) if (!m.slewEnabled[i]) mask |= 1 << i;
        return json_integer(mask);
    });
    add("preScale", [](M m) { return reals16(m.preScale); });
    add("preOffset", [](M m) { return reals16(m.preOffset); });

    add("polyFadeSec", [](M m) { return json_real(m.polyFadeSec); });
    add("quantizerPos", [](M m) { return json_integer(m.quantizerPos); });
    return keys;
}

} // namespace patchkeys
