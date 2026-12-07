#pragma once
// CoreState: the quantizer's settings as a patch saves them, and their JSON keys. Only the module's save and
// load code and the patch JSON tests include this, since it brings in Jansson: the Rack SDK's copy in the
// plugin, and the system's in the headless core tests.
#include "TuningPresets.hpp"
#include "TuningTable.hpp"
#include <jansson.h>
#include <cstdint>
#include <vector>

namespace hi { namespace dsp {
// The quantizer's settings as a patch saves them, with each key's name beside its field: the tuning, scale
// and root, rounding and stickiness, and each channel's quantize enable and octave shift.
struct CoreState {
	// Quantization meta
	float  quantStrength = 1.f;          // "quantStrength"
	int    quantRoundMode = 0;           // "quantRoundMode"
	float  stickinessCents = 5.f;        // "stickinessCents"
	// Tuning / system
	int    edo = 12;                     // "edo"
	int    tuningMode = 0;               // "tuningMode", a TuningMode
	int    nonOctaveSteps = hi::music::defaultNonOctavePreset().steps;        // "nonOctaveSteps"
	float  nonOctavePeriodOct = hi::music::defaultNonOctavePreset().periodOct; // "nonOctavePeriodOct"
	UnequalTuning unequal;              // "unequalNotes", "unequalPeriodCents" and "unequalName", saved only in kTuningUnequal
	std::vector<uint8_t> customMaskGeneric; // "customMaskGeneric"
	// Per‑channel enable + octave shift
	bool   qzEnabled[16] = {false};      // keys: qzEnabled1..qzEnabled16
	int    postOctShift[16] = {0};       // keys: postOctShift1..postOctShift16
	// Scale/root selection
	int    rootNote = 0;                 // "rootNote"
	int    scaleIndex = 0;               // "scaleIndex"
};

// Writes the state's keys into `root`.
void coreToJson(json_t* root, const CoreState& s) noexcept;
// Reads the state's keys from `root`; a missing key keeps its field's value (Old patches in docs/design.md).
void coreFromJson(const json_t* root, CoreState& s) noexcept;
}} // namespace hi::dsp
