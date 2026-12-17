#pragma once
// SettingsJson: every key a module's patch holds, and the plugin's own settings, which Rack keeps for it. Each group of
// QuantaSettings, TuningSettings, ChannelNames, the channels' colors, the preset picked, the panel's theme, the global
// display colors, the readouts' units, a resizable panel's width and the plugin's default theme has its own pair, so a module saves and loads
// the groups it has; settingsToJson and settingsFromJson take every group of QuantaSettings. The channels' pairs and
// those two take the module's channel count, so a patch holds only the channels the module has, such as PolyQuanta's 8.
// Only a module's save and load code and the patch JSON tests include this, since it brings in Jansson: the Rack SDK's
// copy in the plugin, and the system's in the headless core tests. Each reader leaves a field as it was when the patch
// lacks its key, so settings loaded into new ones keep their defaults (Old patches in docs/design.md). Booleans,
// integers and names load only from their own JSON type, and reals from any number.
#include "ChannelNames.hpp"
#include "DisplayColors.hpp"
#include "OutputUnits.hpp"
#include "PresetList.hpp"
#include "QuantaSettings.hpp"
#include "TuningSettings.hpp"
#include "PanelTheme.hpp"
#include <jansson.h>

namespace hi { namespace dsp {

void quantizerToJson(json_t* root, const QuantizerSettings& q) noexcept;
void quantizerFromJson(const json_t* root, QuantizerSettings& q) noexcept;

void strumToJson(json_t* root, const StrumSettings& strum) noexcept;
void strumFromJson(const json_t* root, StrumSettings& strum) noexcept;

void outputToJson(json_t* root, const OutputSettings& out) noexcept;
void outputFromJson(const json_t* root, OutputSettings& out) noexcept;

// The first `count` channels' settings, `count` at most kChannelCount: each direction's slew options under their own
// keys, such as "everyNoteRise1" and "constantTimeFall1". A load leaves the channels past `count` as they were.
void channelsToJson(json_t* root, const ChannelSettings* channels, int count) noexcept;
void channelsFromJson(const json_t* root, ChannelSettings* channels, int count) noexcept;

// Every group of QuantaSettings, with the module's first `channels` channels.
void settingsToJson(json_t* root, const QuantaSettings& s, int channels) noexcept;
void settingsFromJson(const json_t* root, QuantaSettings& s, int channels) noexcept;

// The first `count` channels' names, the module's channels, under "channelNames", an array of them in channel order
// (Channel names in docs/design.md). A name the patch lacks, or holds as anything but a string, keeps the one it had.
void channelNamesToJson(json_t* root, const ChannelNames& names, int count) noexcept;
void channelNamesFromJson(const json_t* root, ChannelNames& names, int count) noexcept;

// The first `count` channels' picks, the module's channels, their colors under "channelColors" and their CV colors
// under "channelCvColors", each an array of their words in channel order, such as "orange" or "matchGlobal"
// (hi::ui::colorPickWord; Lit displays in docs/design.md). A pick the patch lacks, or holds as anything but a word its
// setting offers (hi::ui::kChannelColorPicks, hi::ui::kChannelCvPicks), keeps the one it had, so a "matchChannel" or a
// "rainbow" in "channelColors" does.
void channelColorsToJson(json_t* root, const hi::ui::DisplayColors& colors, int count) noexcept;
void channelColorsFromJson(const json_t* root, hi::ui::DisplayColors& colors, int count) noexcept;

// The tuning: an unequal tuning's notes, period and name only while it plays, the scale only once one is set
// (Patches hold their tunings in docs/design.md), and the reference pitch as its note, "referenceNote", and its Hz,
// "referenceHz" (Reference pitch). A load takes a note only from 0 to 11 and a Hz only above 0.
void tuningToJson(json_t* root, const TuningSettings& t) noexcept;
void tuningFromJson(const json_t* root, TuningSettings& t) noexcept;

// The preset picked (PresetPick), saved only while one is picked: "presetFolder", "user" or "factory", "presetFile", its
// path within the folder, and "presetFingerprint", its fingerprint as 16 hexadecimal digits. A load reads a pick only
// from both a folder of either name and a file, so a patch without them, such as a preset the PRESET box saved, loads
// into a new pick as none picked, while a preset Rack's own Preset menu saved holds its module's pick and brings it
// back (Presets of its own in docs/design.md).
void presetToJson(json_t* root, const PresetPick& pick) noexcept;
void presetFromJson(const json_t* root, PresetPick& pick) noexcept;

// The module's own pick of its panel's theme (Panel theme in docs/design.md), its theme under "themeColor" as its word,
// "default" or a theme's id, such as "orange" (hi::ui::themeWord), and its mode under "themeMode", "default", "light",
// "dark" or "auto" (hi::ui::themeModeWord), each saved whatever the pick. A load takes "default" and any other word
// as a theme's id (hi::ui::themeFromWord), whether a theme read has it or not, so a theme whose file has gone is kept
// and saved again, its panel showing the plugin default's color until its file is back (Themes users build in
// docs/design.md), and a mode's word, and otherwise keeps that part as it was, rather than loading a new module's, so a
// preset the PRESET box saved, which leaves them out (dropNonPresetKeys), keeps the module's own pick when it's
// recalled, as the module keeps its bypass (Presets of its own), while a patch without them, loaded into a new module,
// keeps the new module's Default.
void panelThemeToJson(json_t* root, const hi::ui::Theme& pick) noexcept;
void panelThemeFromJson(const json_t* root, hi::ui::Theme& pick) noexcept;

// The global display colors, "Display color ▸"'s (Lit displays in docs/design.md), each as its word, saved whatever it
// is: the display color under "displayColor", "Channels ▸" under "displayChannelsColor" and "CV ▸" under
// "displayCvColor". A load takes only a word its setting offers (hi::ui::kGlobalDisplayPicks, whose Match theme is
// "matchTheme", hi::ui::kGlobalChannelPicks, hi::ui::kGlobalCvPicks), and otherwise keeps the setting as it was, so a preset the PRESET box saved, which leaves
// them out (dropNonPresetKeys), keeps the module's own when it's recalled, as the panel's theme does.
void displayColorsToJson(json_t* root, const hi::ui::GlobalColors& colors) noexcept;
void displayColorsFromJson(const json_t* root, hi::ui::GlobalColors& colors) noexcept;

// The readouts' units, "Output units ▸"'s pick (Output units in docs/design.md), under "outputUnits" as its word,
// "hertz", "centsFromC4", "centsFromA4" or "centsFromReference" (hi::ui::outputUnitsWord), saved whatever the pick. A
// load takes only one of those words, and otherwise keeps the pick as it was, so a preset the PRESET box saved, which
// leaves it out (dropNonPresetKeys), keeps the module's own when it's recalled, as the panel's theme does, while a patch
// without it, or holding "cents", which no word is now, keeps the module's units: a new module's Hertz.
void outputUnitsToJson(json_t* root, hi::ui::OutputUnits units) noexcept;
void outputUnitsFromJson(const json_t* root, hi::ui::OutputUnits& units) noexcept;

// A resizable panel's width in whole HP, such as Blank's (Blank panel in docs/design.md), under "width", as Rack's own
// Blank saves its width. A load takes only an integer of at least 1, and otherwise keeps the width as it was.
void panelWidthToJson(json_t* root, int hp) noexcept;
void panelWidthFromJson(const json_t* root, int& hp) noexcept;

// The plugin's default theme (Panel theme in docs/design.md) in the plugin's own settings, which Rack keeps in
// settings["pluginSettings"]["FUNmodules"] through the plugin's settingsToJson and settingsFromJson callbacks (the SDK's
// include/plugin/callbacks.hpp), its theme under "defaultThemeColor" and its mode under "defaultThemeMode", as their
// words, such as {"defaultThemeColor": "orange", "defaultThemeMode": "auto"}. A load takes any word but "default" as a
// theme's id, whether a theme read has it or not, so a default whose file has gone is kept and saved again, panels on
// it showing Orange until its file is back (Themes users build in docs/design.md), and "light", "dark" or "auto", and
// otherwise keeps that part as it was, so it stays Orange in Auto until a user's settings hold one, since Rack calls
// settingsFromJson only once they hold the plugin's settings, after the plugin's init has read the plugin's themes and
// the user's.
void defaultThemeToJson(json_t* settings, const hi::ui::Theme& theme) noexcept;
void defaultThemeFromJson(const json_t* settings, hi::ui::Theme& theme) noexcept;

// Removes from `data`, a module's data as dataToJson gives it, what a preset the PRESET box saves never holds: the
// preset picked, since a preset's own file names it, and the panel's look, its theme, the global display colors and the
// readouts' units, which aren't settings (Presets of its own in docs/design.md). A preset holds every setting, the channels' names and
// color picks included, as Rack's own do.
void dropNonPresetKeys(json_t* data) noexcept;

// The fingerprint of what a preset holds of a module whose JSON, as Rack's Module::toJson gives it, is `module`: its
// "params", and its "data" without what dropNonPresetKeys removes, dumped compact with sorted keys and hashed with
// 64-bit FNV-1a (http://www.isthe.com/chongo/tech/comp/fnv/). So the module's bypass, the preset picked, the panel's
// theme, the global display colors and the readouts' units change no fingerprint, and any knob, setting, channel name or channel's pick does.
uint64_t presetFingerprint(const json_t* module) noexcept;

}} // namespace hi::dsp
