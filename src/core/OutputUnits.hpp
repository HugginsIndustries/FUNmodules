#pragma once
// OutputUnits: the units PolyQuanta's readouts show each channel's output in, Hertz or cents from a note of the reference
// pitch's own 12-EDO, and the text a readout shows, without Rack (Output units in docs/design.md). The pick's item is in
// ui/PanelMenus, and its patch key in SettingsJson.
#include "ReferencePitch.hpp"
#include <string>

namespace hi { namespace ui {

// A module's pick of its readouts' units: Hertz in a new module, or cents from the reference pitch's own C4, its A4, or
// the reference itself.
enum class OutputUnits { Hertz, CentsFromC4, CentsFromA4, CentsFromReference };

// The units in the order "Output units ▸" lists them.
const OutputUnits kOutputUnitsPicks[] = {OutputUnits::Hertz, OutputUnits::CentsFromC4, OutputUnits::CentsFromA4, OutputUnits::CentsFromReference};

// The name a menu row shows: "Hertz (Hz)", "Cents from C4 (¢)", "Cents from A4 (¢)" or "Cents from reference (¢)".
const char* outputUnitsName(OutputUnits units);
// The word a patch saves it as: "hertz", "centsFromC4", "centsFromA4" or "centsFromReference".
const char* outputUnitsWord(OutputUnits units);
// Whether `word` is one of those words, and if so the units it names, in `units`.
bool outputUnitsFromWord(const char* word, OutputUnits& units);

// C4, the note 0 V plays by Rack's pitch standard, 1 V per octave from C4, in Hz: the Rack SDK's dsp::FREQ_C4
// (include/dsp/common.hpp), as "Pitch and Frequencies" in https://vcvrack.com/manual/VoltageStandards gives it, an
// oscillator's frequency at its default being f0 · 2^V with f0 C4. Here rather than read from the SDK, since the
// core builds without Rack; the module harness checks the two are the same.
const double kFreqC4 = 261.6256;

// The frequency an output of `volts` plays by Rack's pitch standard, kFreqC4 · 2^volts.
double hertzOf(double volts);

// `hz` with two decimals, rounded half away from 0 to a hundredth of its unit, as cents are (Cents to two decimals):
// in Hz below 10 kHz, such as "261.63 Hz", and in kHz from 10 kHz up, such as "267.90 kHz", the unit picked from the
// value rounded to a hundredth of a Hz, so a value that rounds up to 10 kHz reads "10.00 kHz".
std::string hertzText(double hz);

// The cents an output of `volts` lies above the note `units` counts from on `reference`'s own 12-EDO: its C4, which is
// 0 V at A4 = 440 Hz, so 1 V reads 1200 cents there, its A4, or the reference note itself.
double centsFrom(double volts, OutputUnits units, const hi::dsp::ReferencePitch& reference);

// What a readout shows for an output of `volts` in `units` on `reference`: its frequency (hertzText), or its cents
// (centsFrom) with their sign (centsText), such as "+1200.00¢".
std::string readoutText(double volts, OutputUnits units, const hi::dsp::ReferencePitch& reference);

}} // namespace hi::ui
