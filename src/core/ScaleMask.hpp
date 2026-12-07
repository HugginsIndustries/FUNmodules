#pragma once
// ScaleMask — the scale mask's writers, its degrees and the notes they name, without Rack.
// A mask is root-relative: entry i is the step i steps above the root, as the quantizer reads it
// (see setScale in TuningTable.cpp).
#include "ScaleDefs.hpp"
#include "TuningTable.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace hi { namespace music {

// The 12-EDO note nearest a pitch, counting from C at 0 V.
struct NearestNote {
    int pitchClass;    // 0 = C, 1 = C#, ... 11 = B
    float offsetSemis; // the pitch's distance from that note in semitones, from -0.5 to 0.5
};

// A pitch `semis` semitones above C. A pitch halfway between two notes takes the upper one within 1e-9
// semitones, so the plugin's -funsafe-math-optimizations can't flip one: 24-EDO's step 1 is always C#.
NearestNote nearestNoteOf(double semis);

// Step `step` of an equal tuning with N steps per period of periodOct octaves (1 for an EDO), counting
// from C at step 0.
NearestNote nearestNote(int step, int N, float periodOct);

// The note row `row` of the Degrees menu names in an EDO or non-octave tuning: step (row + root) % N of the
// first period, counting from C at step 0. Row `row` toggles mask entry `row`. In an octave tuning the note
// is the one the row toggles in every octave; in a non-octave tuning it is right in the first period only.
NearestNote degreeNote(int row, int root, int N, float periodOct);

// The note row `row` of the Degrees menu names in an unequal tuning, whose notes are `offsets` cents above
// its first note: note `row`, with Root moving the tuning's first note to its 12-EDO note rootNote mod 12
// (Root moves unequal tunings in docs/design.md).
NearestNote unequalDegreeNote(int row, int rootNote, const std::vector<double>& offsets);

// The 12-EDO note name of pitch class `pitchClass` mod 12, such as "C#".
const char* noteName(int pitchClass);

// A Root or Degrees row's label (Notes named in 12-EDO in docs/design.md): its number, then its note's nearest
// 12-EDO note with the offset in cents to two decimals, such as "4 (E -13.69¢)", or without the offset when it
// rounds to 0.00, such as "0 (C)".
std::string noteLabel(int number, const NearestNote& note);

// The Scale and EDO menus' mask writers. Each returns a root-relative mask with one entry per step,
// so the scale follows the root, and with at least one step on, since a scale always keeps a note.
namespace mask {
// The mask as it plays, which the editors start from: every step on when it has the wrong length or
// no step on (hi::dsp::playsEveryNote), otherwise `mask`.
std::vector<uint8_t> current(const std::vector<uint8_t>& mask, int N);
// Whether step `row` is on in the mask as it plays, as current() reads it, without copying the mask.
bool isOn(const std::vector<uint8_t>& mask, int N, int row);
// A preset scale: its mask, cut or padded with off steps to N entries.
std::vector<uint8_t> fromPreset(const Scale& scale, int N);
// A MOS preset: the given steps on, ignoring any outside 0..N-1.
std::vector<uint8_t> fromSteps(const std::vector<int>& steps, int N);
// "Select aligned 12-EDO notes": the steps that line up with 12-EDO counted from the root, which is
// every (N / 12)-th step when 12 divides N, and otherwise each step within 5 cents of a semitone.
std::vector<uint8_t> aligned12(int N);
// "Select All Notes": every step on.
std::vector<uint8_t> full(int N);
// "Clear to Root": only the root on.
std::vector<uint8_t> rootOnly(int N);
// Whether "Invert Selection" keeps a note: not when every step of the current mask is on.
bool canInvert(const std::vector<uint8_t>& mask, int N);
// "Invert Selection": every step of the current mask flipped, or the current mask when !canInvert.
std::vector<uint8_t> inverted(const std::vector<uint8_t>& mask, int N);
// Whether Degrees row `row` can be flipped and keep a note: not when it's the current mask's only step on.
bool canToggle(const std::vector<uint8_t>& mask, int N, int row);
// A Degrees row: entry `row` of the current mask flipped, or the current mask when !canToggle.
std::vector<uint8_t> toggled(const std::vector<uint8_t>& mask, int N, int row);
// A root and a root-relative mask after a tuning change.
struct Retuned {
    int root;
    std::vector<uint8_t> mask;
};
// A tuning change between EDO and non-octave tunings, from Nsrc to Ndst steps per period (Scales keep their
// shape across tunings in docs/design.md): the root moves to the step of Ndst nearest its position in the
// period, then each note of the scale as it plays (current) to the step nearest its own position, so it lands
// within half a new step of its old pitch, around the period; a scale that plays every note plays every note
// of the new tuning.
Retuned retuned(const std::vector<uint8_t>& mask, int root, int Nsrc, int Ndst);
// A tuning as a tuning change reads it: its notes in one period, in cents above its first note, its period,
// and whether Root moves the tuning, as in an unequal tuning, whose root is a 12-EDO note, rather than
// picking one of its steps, as in EDO and non-octave tunings.
struct TuningShape {
    std::vector<double> offsets;
    double periodCents = 1200.0;
    bool rootMovesTuning = false;
};
// A table's tuning, which Root moves when `rootMovesTuning`.
TuningShape shapeOf(const hi::dsp::TuningTable& table, bool rootMovesTuning);
// A tuning change between any two tunings (Scales keep their shape across tunings): between EDO and
// non-octave tunings, retuned above by their step counts. Into or out of an unequal tuning:
// - the root goes by its position in the period: a step's pitch over its period, and an unequal tuning's root,
//   one of the 12 notes r, which Root moves the tuning to, r/12 of its period, both ways, so it keeps its name
//   between unequal tunings; into an EDO or non-octave tuning it goes to the nearest step, and into an unequal
//   tuning to the nearest of the 12 notes;
// - each note of the scale as it plays keeps its interval above the root, as a share of the period, landing
//   on the new tuning's nearest step or note above the new root, around the period, so the root lands on an
//   unequal tuning's first note.
// Ties, in exact arithmetic, go to the upper step or note. A scale that plays every note plays every note of
// the new tuning. A switch and its way back keep the root when the new tuning has at least as many root
// positions, 12 in an unequal tuning and its steps in another, and keep each note of the scale for which the
// new tuning has a note nearer to it than to any other note of the old one.
Retuned retuned(const std::vector<uint8_t>& mask, int root, const TuningShape& from, const TuningShape& to);
} // namespace mask

// Naming a mask after the preset that holds its scale, on the Scale menu's header and with its
// checkmark.
namespace scale {
// Whether two masks of the same length hold the same scale, each read from its first note on.
bool masksEqual(const std::vector<uint8_t>& mask1, const std::vector<uint8_t>& mask2);
// The preset of `numScales` presets `scales` that holds the scale in `customMask`: preset `scaleIndex`, the
// one last picked, when it does, since two presets can hold the same notes, and otherwise the first that
// does. nullptr when none does.
const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, const Scale* scales, int numScales, int scaleIndex);
// The same among the presets of `edo`.
const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, int edo, int scaleIndex);
// The preset scales the Scale menu lists for a tuning (TuningMode), under `label`: an EDO's own, a non-octave
// tuning's for its step count, under its preset's group, and 12-EDO's for an unequal tuning of 12 notes per
// octave, so Pythagorean with Major plays Pythagorean major (Scale presets in unequal tunings in
// docs/design.md); none, `scales` null, for other unequal tunings and an EDO beyond 120.
struct PresetScales {
    const Scale* scales = nullptr;
    int count = 0;
    std::string label;
};
PresetScales presetScales(int tuningMode, int edo, int nonOctaveSteps, float nonOctavePeriodOct, const hi::dsp::UnequalTuning& unequal);
} // namespace scale

}} // namespace hi::music
