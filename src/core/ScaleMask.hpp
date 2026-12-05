#pragma once
// ScaleMask — the scale mask's writers, its degrees and the notes they name, without Rack.
// A mask is root-relative: entry i is the step i steps above the root, as the quantizer reads it
// (see _isAllowedStepRootRel in PolyQuantaCore.cpp).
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
// so the scale follows the root.
namespace mask {
// The mask as the editors read it: `mask` when it has N entries, otherwise every step off.
std::vector<uint8_t> current(const std::vector<uint8_t>& mask, int N);
// A preset scale: its mask, cut or padded with off steps to N entries.
std::vector<uint8_t> fromPreset(const Scale& scale, int N);
// A MOS preset: the given steps on, ignoring any outside 0..N-1.
std::vector<uint8_t> fromSteps(const std::vector<int>& steps, int N);
// "Select aligned 12-EDO notes": the steps that line up with 12-EDO counted from the root, which is
// every (N / 12)-th step when 12 divides N, and otherwise each step within 5 cents of a semitone.
std::vector<uint8_t> aligned12(int N);
// "Select All Notes" and "Clear All Notes".
std::vector<uint8_t> filled(int N, bool on);
// "Invert Selection": every step of the current mask flipped.
std::vector<uint8_t> inverted(const std::vector<uint8_t>& mask, int N);
// A Degrees row: entry `row` of the current mask flipped.
std::vector<uint8_t> toggled(const std::vector<uint8_t>& mask, int N, int row);
// An EDO change: each step of the current mask moved to the nearest step of Ndst, or to the top
// step when it rounds up to Ndst.
std::vector<uint8_t> resampled(const std::vector<uint8_t>& mask, int Nsrc, int Ndst);
// An EDO change: the root moved to the nearest step of Ndst.
int resampledRoot(int root, int Nsrc, int Ndst);
} // namespace mask

// Naming a mask after the preset that holds its scale, on the status line and with the Scale
// menu's checkmark.
namespace scale {
// Whether two masks of the same length hold the same scale, each read from its first note on.
bool masksEqual(const std::vector<uint8_t>& mask1, const std::vector<uint8_t>& mask2);
// The preset of `edo` that holds the scale in `customMask`: preset `scaleIndex`, the one last picked,
// when it does, since two presets can hold the same notes, and otherwise the first that does.
// nullptr when none does.
const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, int edo, int scaleIndex);
} // namespace scale

}} // namespace hi::music
