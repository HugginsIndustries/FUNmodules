#pragma once
// ReferencePitch: the reference pitch every tuning sits on, a note at a frequency, and the standards "Reference pitch ▸"
// lists, without Rack (Reference pitch in docs/design.md). The tables place each tuning on its reference note
// (placeOnReference in TuningTable.hpp), and the quantizer moves the note it plays by the reference's shift.
#include <string>
#include <vector>

namespace hi { namespace dsp {

// Rack's A4 in Hz, the pitch 0.75 V plays by its standard, 1 V per octave from C4: the Rack SDK's dsp::FREQ_A4
// (include/dsp/common.hpp). Here rather than read from the SDK, since the core builds without Rack; the module harness
// checks the two are the same. Every reference is measured from it, so A4 = 440 Hz moves no note by a bit, where
// measuring from dsp::FREQ_C4, 261.6256 Hz, would put A4 at the float 0.74999976 V rather than 0.75.
const double kRackA4Hz = 440.0;

// A reference pitch: the note `note`, a pitch class in octave 4, 9 for A4 or 0 for C4, sounding at `hz`. A new
// module's is A4 = 440 Hz, which plays exactly Rack's standard.
struct ReferencePitch {
    int note = 9;                  // "referenceNote", 0 = C to 11 = B
    double hz = kRackA4Hz;         // "referenceHz"
};
inline bool operator==(const ReferencePitch& a, const ReferencePitch& b) { return a.note == b.note && a.hz == b.hz; }
inline bool operator!=(const ReferencePitch& a, const ReferencePitch& b) { return !(a == b); }

// The reference note's pitch by Rack's standard, in cents above 0 V, middle C: 900 for A4, 0 for C4. The quantizer reads
// its input as Rack's notes, so every tuning is placed with its note nearest this one on it.
double referenceNoteCents(const ReferencePitch& reference);

// How far the reference moves every note from Rack's standard, in cents: the reference's distance from its note's
// pitch there, such as -101.27 cents at A4 = 415 Hz, or -37.63 cents at C4 = 256 Hz. Exactly 0 at A4 = 440 Hz.
double referenceShiftCents(const ReferencePitch& reference);

}} // namespace hi::dsp

namespace hi { namespace music {

// A standard "Reference pitch ▸" lists: its pitch, and its name, such as "Concert pitch", or "" for one without.
struct ReferenceStandard {
    hi::dsp::ReferencePitch pitch;
    const char* name;
};

// The 15 standards, low to high, each as its sources give it; ReferencePitch.cpp cites them.
const std::vector<ReferenceStandard>& referenceStandards();

// A reference as "Reference pitch ▸" shows its pick: its note in octave 4 and its Hz, such as "A4 = 440 Hz",
// "A4 = 422.5 Hz" or "C4 = 256 Hz".
std::string referenceText(const hi::dsp::ReferencePitch& reference);

// A standard's row in "Reference pitch ▸": its text with its name, such as "A4 = 440 Hz (Concert pitch)", or its text
// alone, such as "A4 = 442 Hz".
std::string referenceRowText(const ReferenceStandard& standard);

}} // namespace hi::music
