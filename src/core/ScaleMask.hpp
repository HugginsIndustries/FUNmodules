#pragma once
// ScaleMask — the scale mask's writers, its degrees and the notes they name, without Rack.
// A mask is root-relative: entry i is the step i steps above the root, as the quantizer reads it
// (see setScale in TuningTable.cpp).
#include "ScaleDefs.hpp"
#include <cstdint>
#include <vector>

namespace hi { namespace music {

// The 12-EDO note nearest a step of a tuning, counting from C at step 0 (0 V).
struct NearestNote {
    int pitchClass;    // 0 = C, 1 = C#, ... 11 = B
    float offsetSemis; // the step's distance from that note in semitones, from -0.5 to 0.5
};

// Step `step` of a tuning with N steps per period of periodOct octaves (1 for an EDO).
NearestNote nearestNote(int step, int N, float periodOct);

// The note row `row` of the Degrees menu names: step (row + root) % N of the first period, counting
// from C at step 0. Row `row` toggles mask entry `row`. In an octave tuning the note is the one the
// row toggles in every octave; in a non-octave TET it is right in the first period only.
NearestNote degreeNote(int row, int root, int N, float periodOct);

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
// A tuning change from Nsrc to Ndst steps per period (Scales keep their shape across tunings in
// docs/design.md): the root moves to the step of Ndst nearest its position in the period, then each note of
// the scale as it plays (current) to the step nearest its own position, so it lands within half a new step
// of its old pitch, around the period; a scale that plays every note plays every note of the new tuning.
Retuned retuned(const std::vector<uint8_t>& mask, int root, int Nsrc, int Ndst);
} // namespace mask

// Naming a mask after the preset that holds its scale, on the Scale menu's header and with its
// checkmark.
namespace scale {
// Whether two masks of the same length hold the same scale, each read from its first note on.
bool masksEqual(const std::vector<uint8_t>& mask1, const std::vector<uint8_t>& mask2);
// The preset of `edo` that holds the scale in `customMask`: preset `scaleIndex`, the one last picked,
// when it does, since two presets can hold the same notes, and otherwise the first that does.
// nullptr when none does.
const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, int edo, int scaleIndex);
} // namespace scale

}} // namespace hi::music
