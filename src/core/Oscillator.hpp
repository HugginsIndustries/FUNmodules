#pragma once
// Oscillator: each channel's phase, which its rate moves on, with no Rack dependency, so the vibrato (Vibrato.hpp)
// runs on it and core_tests checks it. A wave is a way to read the phase, such as its sine,
// so whatever runs it decides when the phase moves or starts again. Inline, since the engine runs it for every
// channel on every sample.
#include <cmath>
#include "QuantaSettings.hpp" // kChannelCount

namespace hi { namespace dsp {

// sin(2π × cycles), by core's own polynomial, since core builds without the Rack SDK's rack::simd::sin: the phase
// folded to within a quarter cycle of 0, by the period and sin(2πx) = sin(2π(1/2 - x)), then sin's Taylor series to
// x^9, whose error is largest at a quarter cycle, (π/2)^11 / 11!, about 3.6e-6.
inline float sineOfCycles(double cycles) {
    double x = cycles - std::floor(cycles);         // 0 to 1
    if (x > 0.75) x -= 1.0;                         // -1/4 to 3/4
    else if (x > 0.25) x = 0.5 - x;                 // -1/4 to 1/4
    const double y = 6.283185307179586 * x;         // -π/2 to π/2
    const double y2 = y * y;
    return (float)(y * (1.0 + y2 * (-1.0 / 6.0 + y2 * (1.0 / 120.0 + y2 * (-1.0 / 5040.0 + y2 * (1.0 / 362880.0))))));
}

// Each channel's phase, in cycles from 0 to 1. It's a double, so a slow rate keeps its period exactly: in float, a
// sample's step at 0.1 Hz is only 35 ulps of a phase near 1.
struct Oscillator {
    double phase[kChannelCount] = {};

    // Sets channel c's phase to 0, where its sine is 0 and rising.
    void reset(int c) { phase[c] = 0.0; }
    // Moves channel c's phase on by hz × sampleTime cycles, wrapping at 1.
    void advance(int c, float hz, float sampleTime) {
        const double p = phase[c] + (double)hz * (double)sampleTime;
        phase[c] = p - std::floor(p);
    }
    // sin(2π × channel c's phase), from -1 to 1.
    float sine(int c) const { return sineOfCycles(phase[c]); }
};

}} // namespace hi::dsp
