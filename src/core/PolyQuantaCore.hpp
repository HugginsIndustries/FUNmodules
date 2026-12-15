#pragma once
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

// PolyQuantaCore: PolyQuanta's shared constants, its DSP helpers (clamp and the quantize strength's blend), and small
// pure utilities such as isDevVersion, with no Rack dependency, so core_tests checks them.

namespace hi { namespace consts {
// Constants the module and its helpers share
static constexpr float MAX_VOLT_CLAMP = 10.f;   // the output limit, ±10 V (Output limit in docs/design.md)
static constexpr float LED_SCALE_V    = 10.f;   // LED normalization divisor
static constexpr float MIN_SEC        = 1e-4f;  // shortest TIME knob time above 0, 0.1 ms an octave; a slew time at or below it is no glide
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

// A knob's value through `convert`, worked out again when the value played moves, by its knob or its CV, for a
// conversion the engine would otherwise make for every channel on every sample, such as a TIME knob's or a RATE
// knob's powf.
template <float (*convert)(float)>
struct CachedKnob {
    float knob = 0.f;                       // the knob the cached value is for
    float value = convert(0.f);

    float get(float k) {
        if (k != knob) { knob = k; value = convert(k); }
        return value;
    }
};
}} // namespace hi::dsp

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
