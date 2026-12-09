#pragma once
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
#include <map>
#include <unordered_set>
#include <set>


// PolyQuantaCore: PolyQuanta's shared constants, its DSP helpers (output clipping, 1 V/oct conversions, the Range
// stage and poly width), the MOS helpers the Scale menu uses, and small pure utilities such as isDevVersion, with
// no Rack dependency, so core_tests checks them.

namespace hi { namespace consts {
// Constants the module and its helpers share
static constexpr float MAX_VOLT_CLAMP = 10.f;   // Output clamp (±10 V typical)
static constexpr float LED_SCALE_V    = 10.f;   // LED normalization divisor
static constexpr float MIN_SEC        = 1e-4f;  // shortest slew knob time, 0.1 ms an octave; a slew time at or below it is no glide
static constexpr float MAX_SEC        = 10.f;   // 10 s max
static constexpr float EPS_ERR        = 1e-4f;  // tiny error epsilon for early-out and guards
}} // namespace hi::consts

namespace hi { namespace dsp {
// `x` limited to [lo, hi] as rack::clamp limits it, so core code reads values as it did with Rack's: a float through
// fmax of fmin, an int through max of min
inline float clamp(float x, float lo, float hi) { return std::fmax(std::fmin(x, hi), lo); }
inline int clamp(int x, int lo, int hi) { return std::max(std::min(x, hi), lo); }

// The quantize strength's blend of a channel's input with its note, which both signal chains play (Quantize strength
// in docs/design.md): strength 1 plays the note exactly, whatever the input, and lower strengths move toward the
// input. A channel at strength 0 skips the quantizer and plays its input (Raw voices at 0%), so it isn't blended.
inline float strengthBlend(float note, float input, float strength) { return note + (input - note) * (1.f - strength); }
}} // namespace hi::dsp

namespace hi { namespace dsp { namespace clip {
// Hard clamp to ±maxV
float hard(float v, float maxV);
// Soft clip with 1 V knee approaching ±maxV without compressing interior range.
// Cosine easing over the final 1 V knee; exact pass-through below.
float soft(float v, float maxV);
}}} // namespace hi::dsp::clip

namespace hi { namespace dsp { namespace glide {
// 1 V/oct conversions between volts and semitones
float voltsToSemitones(float v);
float semitonesToVolts(float s);
}}} // namespace hi::dsp::glide

namespace hi { namespace dsp { namespace range {
// The Range stage's mode: Clip limits the input to the window, and Scale compresses it into the window
enum class Mode { Clip = 0, Scale = 1 };
// Map UI index to half-range (±limit) in volts.
float clipLimitFromIndex(int idx);
// Apply pre-quant range handling around 0V only; optionally soft clip in Clip mode.
float apply(float v, Mode mode, float clipLimit, bool soft);
}}} // namespace hi::dsp::range

// -----------------------------------------------------------------------------
// MOS (Moment of Symmetry) helpers, which the Scale menu's MOS presets and its
// header's MOS detection use, and the poly width.
// -----------------------------------------------------------------------------
namespace hi { namespace music { namespace mos {
// Curated generator-count suggestions per division N (read-only map)
extern const std::map<int, std::vector<int>> curated;
int gcdInt(int a, int b);                              // greatest common divisor, never negative
std::vector<int> generateCycle(int N, int g, int m);   // up to m steps of N a chain of generator g reaches, sorted
bool isMOS(const std::vector<int>& pcs, int N);        // whether 2 or more sorted steps of N have one or two step sizes
int findBestGenerator(int N, int m);                   // the generator of N's most even m-note MOS, nearest 7 or 3 twelfths of N on a tie
std::string patternLS(const std::vector<int>& pcs, int N); // sorted steps of N as their L and S step pattern
// Whether a root-relative mask (one entry per step of N) is a mode of a MOS scale: two step sizes,
// and the chain of its m notes spaced by a generator g coprime with N, rotated so any note of the
// chain is the root. Rotations are tried from the chain that starts at the root, so the generator
// found stacks up from the root over most of the scale, the smaller one on a tie. Needs 2 to 24 notes.
bool findMOS(const std::vector<uint8_t>& mask, int N, int& mOut, int& gOut);
}}} // namespace hi::music::mos

namespace hi { namespace dsp { namespace poly {
// The channels to process: the input's when it's connected, otherwise maxCh, at most maxCh.
int processWidth(bool inputConnected, int inputChannels, int maxCh = 16);
}}} // namespace hi::dsp::poly

namespace hi { namespace util {
// Whether a plugin version is a dev build's, one with a "-dev" suffix such as "2.1.0-dev.12", which the module
// menus' developer tools, such as the layout export, show only in.
bool isDevVersion(const std::string& version);
}} // namespace hi::util

// -----------------------------------------------------------------------------
// Test runner forward declaration (only visible when UNIT_TESTS).
// This keeps production builds free of the test symbol while allowing the
// standalone console runner to link against core logic.
// -----------------------------------------------------------------------------
#ifdef UNIT_TESTS
namespace pqtests { int run_core_tests(); }
#endif
