#pragma once
// SettingsJson: every key a module's patch holds. Each group of QuantaSettings, and TuningSettings, has its own pair,
// so a module saves and loads the groups it has; settingsToJson and settingsFromJson take every group of
// QuantaSettings. The randomizer's knob settings (Randomizer.hpp) have their own pair, which a module calls beside
// them. Only a module's save and load code and the patch JSON tests include this, since it brings in
// Jansson: the Rack SDK's copy in the plugin, and the system's in the headless core tests.
// Each reader leaves a field as it was when the patch lacks its key, so settings loaded into new ones keep their
// defaults (Old patches in docs/design.md). Booleans and integers load only from their own JSON type, and reals from
// any number.
#include "QuantaSettings.hpp"
#include "Randomizer.hpp"
#include "TuningSettings.hpp"
#include <jansson.h>

namespace hi { namespace dsp {

void quantizerToJson(json_t* root, const QuantizerSettings& q) noexcept;
void quantizerFromJson(const json_t* root, QuantizerSettings& q) noexcept;

void strumToJson(json_t* root, const StrumSettings& strum) noexcept;
void strumFromJson(const json_t* root, StrumSettings& strum) noexcept;

void outputToJson(json_t* root, const OutputSettings& out) noexcept;
void outputFromJson(const json_t* root, OutputSettings& out) noexcept;

void globalsToJson(json_t* root, const GlobalKnobSettings& g) noexcept;
void globalsFromJson(const json_t* root, GlobalKnobSettings& g) noexcept;

void randomizeTimingToJson(json_t* root, const RandomizeTiming& r) noexcept;
void randomizeTimingFromJson(const json_t* root, RandomizeTiming& r) noexcept;

// The 16 channels' settings: each quantize strength, period shift, detune, vibrato setting and slew option under its own
// key, each scale in an array of 16, and the slews as one mask with a channel's bit set when its slew is off.
void channelsToJson(json_t* root, const ChannelSettings (&channels)[kChannelCount]) noexcept;
void channelsFromJson(const json_t* root, ChannelSettings (&channels)[kChannelCount]) noexcept;

// Every group of QuantaSettings.
void settingsToJson(json_t* root, const QuantaSettings& s) noexcept;
void settingsFromJson(const json_t* root, QuantaSettings& s) noexcept;

// Each knob's Randomize section (Randomize per knob in docs/design.md): for each kind, slews, offsets and shapes, its
// tick, Amount, Chance, min and max each in an array with one entry per knob, such as "rndSlewAmount" with 16, an
// offset's range in periods of the tuning, as "rndOffsetMinPeriods" and "rndOffsetMaxPeriods", and the shapes' rise
// then fall. An entry a patch lacks keeps its default.
void knobRandomizeToJson(json_t* root, const KnobRandomizeSettings& r) noexcept;
void knobRandomizeFromJson(const json_t* root, KnobRandomizeSettings& r) noexcept;

// The tuning: an unequal tuning's notes, period and name only while it plays, and the scale only once one is set
// (Patches hold their tunings in docs/design.md).
void tuningToJson(json_t* root, const TuningSettings& t) noexcept;
void tuningFromJson(const json_t* root, TuningSettings& t) noexcept;

}} // namespace hi::dsp
