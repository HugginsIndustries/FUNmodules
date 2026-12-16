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

// The keys in the order dataToJson writes them.
inline std::vector<PatchKey> patchKeys() {
    typedef const PolyQuanta& M;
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

    // Each channel's slew options, each direction's under its own key, its CHANGE gate's length, and its DEPTH's
    // Depth in steps and Steps stay in scale; its knobs are params, which Rack saves
    for (int i = 0; i < PolyQuanta::kChannels; ++i) {
        add(channel("everyNoteRise", i), [i](M m) { return json_boolean(m.settings.channels[i].everyNote[hi::dsp::kRise]); });
        add(channel("everyNoteFall", i), [i](M m) { return json_boolean(m.settings.channels[i].everyNote[hi::dsp::kFall]); });
        add(channel("constantTimeRise", i), [i](M m) { return json_boolean(m.settings.channels[i].constantTime[hi::dsp::kRise]); });
        add(channel("constantTimeFall", i), [i](M m) { return json_boolean(m.settings.channels[i].constantTime[hi::dsp::kFall]); });
        add(channel("changeGateSec", i), [i](M m) { return json_real(m.settings.channels[i].changeGateSec); });
        add(channel("depthInSteps", i), [i](M m) { return json_boolean(m.settings.channels[i].depthInSteps); });
        add(channel("stepsInScale", i), [i](M m) { return json_boolean(m.settings.channels[i].stepsInScale); });
    }

    // The channels' names, as an array (Channel names)
    add("channelNames", [](M m) {
        json_t* a = json_array();
        for (int c = 0; c < PolyQuanta::kChannels; ++c) json_array_append_new(a, json_string(m.names.names[c].c_str()));
        return a;
    });

    // The channels' color and CV color picks, each as an array of their words (Lit displays)
    add("channelColors", [](M m) {
        json_t* a = json_array();
        for (int c = 0; c < PolyQuanta::kChannels; ++c) json_array_append_new(a, json_string(hi::ui::colorPickWord(m.displayColors.colors[c])));
        return a;
    });
    add("channelCvColors", [](M m) {
        json_t* a = json_array();
        for (int c = 0; c < PolyQuanta::kChannels; ++c) json_array_append_new(a, json_string(hi::ui::colorPickWord(m.displayColors.cvColors[c])));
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
    // The reference pitch, its note and its Hz, whatever they are (Reference pitch)
    add("referenceNote", [](M m) { return json_integer(m.tuning.settings().reference.note); });
    add("referenceHz", [](M m) { return json_real(m.tuning.settings().reference.hz); });

    // The preset picked, only while one is, its fingerprint as 16 hexadecimal digits (Presets of its own)
    add("presetFolder", [](M m) -> json_t* {
        if (!m.preset.picked()) return nullptr;
        return json_string(m.preset.folder == hi::dsp::kUserPresets ? "user" : "factory");
    });
    add("presetFile", [](M m) -> json_t* { return m.preset.picked() ? json_string(m.preset.file.c_str()) : nullptr; });
    add("presetFingerprint", [](M m) -> json_t* {
        return m.preset.picked() ? json_string(rack::string::f("%016llx", (unsigned long long)m.preset.fingerprint).c_str()) : nullptr;
    });

    // The panel's theme, the module's own pick, its theme and its mode each as its word, whatever the pick (Panel
    // theme)
    add("themeColor", [](M m) { return json_string(hi::ui::themeWord(m.panelTheme.id).c_str()); });
    add("themeMode", [](M m) { return json_string(hi::ui::themeModeWord(m.panelTheme.mode)); });

    // The global display colors, each as its word, whatever it is (Lit displays)
    add("displayColor", [](M m) { return json_string(hi::ui::colorPickWord(m.displayColors.global.display)); });
    add("displayChannelsColor", [](M m) { return json_string(hi::ui::colorPickWord(m.displayColors.global.channels)); });
    add("displayCvColor", [](M m) { return json_string(hi::ui::colorPickWord(m.displayColors.global.cv)); });

    // The readouts' units, as their word, whatever they are (Output units)
    add("outputUnits", [](M m) { return json_string(hi::ui::outputUnitsWord(m.outputUnits)); });
    return keys;
}

} // namespace patchkeys
