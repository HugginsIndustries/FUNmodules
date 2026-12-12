#pragma once
// Oscillator: each channel's phase, which its rate moves on, and the waves read from a phase, with no Rack dependency,
// so the vibrato (Vibrato.hpp) runs on it and core_tests checks it. A wave is a way to read the phase, such as its sine,
// so whatever runs it decides when the phase moves or starts again, and several waves can read one phase. Inline, since
// the engine runs it for every channel on every sample.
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

// The triangle through the sine's points: 0 at a whole cycle, climbing to 1 a quarter in, down to -1 three quarters
// in, and back up to 0, folded as the sine is.
inline float triangleOfCycles(double cycles) {
    double x = cycles - std::floor(cycles);         // 0 to 1
    if (x > 0.75) x -= 1.0;                         // -1/4 to 3/4
    else if (x > 0.25) x = 0.5 - x;                 // -1/4 to 1/4
    return (float)(4.0 * x);
}

// The waves a phase reads as, in the WAVE knob's order (Vibrato in docs/design.md).
enum class Wave : int { Sine = 0, Triangle = 1, Square = 2 };

// Width's bend of the phase, which the sine and the triangle read it through (Vibrato in docs/design.md): the climb,
// from the plain wave's trough three quarters into its cycle to its peak a quarter in, takes `width` of each cycle and
// the drop the rest, each stretched evenly, so the climb's middle stays at a whole cycle. The joins are at the peak and
// the trough, where the sine is flat, so its curves stay round. At a half width the phase reads exactly as it is. The
// scales are worked out only when the width changes, since dividing on every sample costs.
struct WidthBend {
    float width = 0.5f;         // the climb's share of each cycle, 0 to 1
    double climbScale = 1.0;    // the plain wave's cycles for each cycle through the climb, 0.5 / width
    double dropScale = 1.0;     // and through the drop, 0.5 / (1 - width)

    // Sets the width, from 0 to 1. A climb or a drop of no length is never read, so its scale stays 0.
    void set(float w) {
        if (w == width) return;
        width = w;
        climbScale = w > 0.f ? 0.5 / (double)w : 0.0;
        dropScale = w < 1.f ? 0.5 / (1.0 - (double)w) : 0.0;
    }

    // The plain wave's phase at `phase`, both from 0 to 1. At a half width it's the phase itself, returned at once, so
    // the default sine reads every phase exactly as it is, where the segments' sums would round it.
    double operator()(double phase) const {
        if (width == 0.5f) return phase;
        const double half = 0.5 * (double)width;
        if (phase < half) return phase * climbScale;                            // the climb's top half
        if (phase < 1.0 - half) return 0.25 + (phase - half) * dropScale;       // the drop
        return 0.75 + (phase - (1.0 - half)) * climbScale;                      // the climb's bottom half
    }

    // The phase, from 0 to 1, where the climb passes the plain wave's phase `cycles`, from -1/4 to 1/4.
    double climbPhase(double cycles) const {
        const double p = cycles * 2.0 * (double)width;
        return p - std::floor(p);
    }
};

// Wave `wave` at `phase`, from -1 to 1: the sine or the triangle of the phase as `bend` bends it, or the square, 1 for
// the width's share of each cycle from its start and -1 for the rest, so the width is its pulse width and at a half
// width it's high while the sine is.
inline float waveOf(Wave wave, double phase, const WidthBend& bend) {
    switch (wave) {
        case Wave::Triangle: return triangleOfCycles(bend(phase));
        case Wave::Square: return phase < (double)bend.width ? 1.f : -1.f;
        default: return sineOfCycles(bend(phase));
    }
}

// Each channel's phase, in cycles from 0 to 1. It's a double, so a slow rate keeps its period exactly: in float, a
// sample's step at 0.1 Hz is only 35 ulps of a phase near 1.
struct Oscillator {
    double phase[kChannelCount] = {};

    // Sets channel c's phase to 0, where its sine is 0 and rising.
    void reset(int c) { phase[c] = 0.0; }
    // Moves channel c's phase on by hz × speed × sampleTime cycles, wrapping at 1, and returns whether it wrapped, which
    // ends a cycle. A speed of 1 moves it at the rate. It wraps by floor, so a step of more than a cycle, a cycle of a
    // few samples at the top rate and twice its speed, keeps the cycle's length, and it ends at most one cycle a sample,
    // so whatever draws at a cycle's start draws at most once a sample.
    bool advance(int c, float hz, double speed, float sampleTime) {
        const double p = phase[c] + (double)hz * speed * (double)sampleTime;
        phase[c] = p - std::floor(p);
        return p >= 1.0;
    }
    // Wave `wave` at channel c's phase, read through `bend` (waveOf).
    float wave(int c, Wave wave, const WidthBend& bend) const { return waveOf(wave, phase[c], bend); }
};

}} // namespace hi::dsp
