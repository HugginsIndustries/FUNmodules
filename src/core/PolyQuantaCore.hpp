#pragma once
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
// (Relocated helpers add'l includes)
#include <map>
#include <unordered_set>
#include <set>


// PolyQuantaCore: pure DSP helpers extracted from PolyQuanta.cpp.
// IMPORTANT: All functions and constants are moved verbatim (logic, math,
// strings) to avoid any behavior change. Original comments are preserved
// where they conveyed semantics; brief one-line summaries added for clarity.
// Namespaces mirror original structure (hi::consts, hi::dsp::{clip,glide,range}).
// This lets existing call sites remain unchanged aside from including this header.

namespace hi { namespace consts {
// Global reusable constants — C++11 friendly (verbatim move)
static constexpr float MAX_VOLT_CLAMP = 10.f;   // Output clamp (±10 V typical)
static constexpr float LED_SCALE_V    = 10.f;   // LED normalization divisor
static constexpr float MIN_SEC        = 1e-4f;  // shortest slew knob time, 0.1 ms; a glide time at or below it is no glide
static constexpr float MAX_SEC        = 10.f;   // 10 s max
static constexpr float EPS_ERR        = 1e-4f;  // tiny error epsilon for early-out and guards
}} // namespace hi::consts

namespace hi { namespace dsp { namespace clip {
// Hard clamp to ±maxV (verbatim)
float hard(float v, float maxV);
// Soft clip with 1 V knee approaching ±maxV without compressing interior range.
// Cosine easing over the final 1 V knee; exact pass-through below.
float soft(float v, float maxV);
}}} // namespace hi::dsp::clip

namespace hi { namespace dsp { namespace glide {
// 1 V/oct helpers (verbatim)
float voltsToSemitones(float v);
float semitonesToVolts(float s);
}}} // namespace hi::dsp::glide

namespace hi { namespace dsp { namespace range {
// Range mode (verbatim enum)
enum class Mode { Clip = 0, Scale = 1 };
// Map UI index to half-range (±limit) in volts.
float clipLimitFromIndex(int idx);
// Apply pre-quant range handling around 0V only; optionally soft clip in Clip mode.
float apply(float v, Mode mode, float clipLimit, bool soft);
}}} // namespace hi::dsp::range

// -----------------------------------------------------------------------------
// MOS (Moment of Symmetry) helpers and lightweight poly
// width helper moved from top of PolyQuanta.cpp. Behavior unchanged. Public
// surface kept minimal (only symbols referenced by PolyQuanta.cpp exposed).
// -----------------------------------------------------------------------------
namespace hi { namespace music { namespace mos {
// Curated generator-count suggestions per division N (read-only map)
extern const std::map<int, std::vector<int>> curated; // relocated
int gcdInt(int a, int b);                              // relocated
std::vector<int> generateCycle(int N, int g, int m);   // relocated
bool isMOS(const std::vector<int>& pcs, int N);        // relocated
int findBestGenerator(int N, int m);                   // relocated
std::string patternLS(const std::vector<int>& pcs, int N); // relocated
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

// -----------------------------------------------------------------------------
// Test runner forward declaration (only visible when UNIT_TESTS).
// This keeps production builds free of the test symbol while allowing the
// standalone console runner to link against core logic.
// -----------------------------------------------------------------------------
#ifdef UNIT_TESTS
namespace pqtests { int run_core_tests(); }
#endif
