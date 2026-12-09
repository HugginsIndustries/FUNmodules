#pragma once
// Slew: PolyQuanta's per-channel slew stage, the shape knobs' powers and the slew-time knob taper, with no Rack
// dependency so core_tests can drive them.
#include "PolyQuantaCore.hpp"

namespace hi { namespace dsp { namespace glide {

// Slew time in seconds, the time an octave's move takes, for a slew-time knob in [0, 1]: 0 at the knob's minimum, so a
// knob at 0 adds no glide, and above it exponential from consts::MIN_SEC to consts::MAX_SEC.
float knobToSec(float knob);
// The knob position for a slew time; times at or below consts::MIN_SEC give 0.
float secToKnob(float sec);

// knobToSec() for one knob, recomputed only when the knob moves, since the engine reads every slew knob
// on every sample and each conversion is a powf.
struct KnobTime {
    float knob = -1.f;                     // the knob the cached time is for; knobToSec(-1) is 0, as cached
    float sec = 0.f;

    float get(float k) {
        if (k != knob) { knob = k; sec = knobToSec(k); }
        return sec;
    }
};

// The slew's law follows Bogaudio's shaped slew limiter, ShapedSlewLimiter::next and RiseFallShapedSlewLimiter in
// BogaudioModules (GPL-3.0, as FUNmodules is):
// https://raw.githubusercontent.com/bogaudio/BogaudioModules/master/src/dsp/signal.cpp and
// https://raw.githubusercontent.com/bogaudio/BogaudioModules/master/src/slew_common.cpp

// The slew's reference move, in volts: an octave, which takes exactly the slew's time at every shape. Bogaudio's is
// 10 V.
static constexpr double kSlewReferenceVolts = 1.0;

// The power of the slew's law for a rise or fall shape knob in [-1, 1], as RiseFallShapedSlewLimiter::shape maps it:
// 1 at 0, a constant rate, falling to 0.1 fully left, which starts fast and finishes slow, and rising to 2 fully
// right, which starts slow and finishes fast.
float shapePower(float shape);

// One channel's slew, which follows its target every sample (Shape curves in docs/design.md). Each sample it takes
// the distance left, d, as f = d / kSlewReferenceVolts, raises it to the power, takes away the share of the slew's
// time the sample lasts, floored at 0, and takes the power's root again: the value moves toward the target by
// kSlewReferenceVolts times the difference, never past it. So a move of d takes the slew's time times
// (d / kSlewReferenceVolts)^power, and the slew keeps no record of where a move started. The rise power applies while
// the target is above the value and the fall power while it's below. The value is a double, so a long move's last
// steps aren't lost to a float's rounding.
struct Slew {
    double out = 0.0;

    // Sets the value without gliding.
    void reset(float v) { out = v; }

    // Moves toward target by one sample of dt seconds and returns the new value. A sec at or below consts::MIN_SEC is
    // no glide: the value follows the target, so a glide turned on later starts from the current value.
    float process(float target, float sec, float risePower, float fallPower, float dt);
};

}}} // namespace hi::dsp::glide
