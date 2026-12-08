#pragma once
// Slew: PolyQuanta's per-channel slew stage and the slew-time knob taper, with no Rack dependency
// so core_tests can drive them.
#include "PolyQuantaCore.hpp"

namespace hi { namespace dsp { namespace glide {

// Glide time in seconds for a slew-time knob in [0, 1]: 0 at the knob's minimum, so a knob at 0
// adds no glide, and above it exponential from consts::MIN_SEC to consts::MAX_SEC.
float knobToSec(float knob);
// The knob position for a glide time; times at or below consts::MIN_SEC give 0.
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

// Rate multiplier for a rise or fall shape knob in [-1, 1]. It scales the glide's rate in that
// direction, so it changes the glide time, not the glide's curve: 0 gives 1, Log (below 0) speeds
// the glide up, to (e^8 - 1) / 8, about 373 times, at -1, and Exp (above 0) slows it, to 4/7 at +1.
float shapeRateMul(float shape);

// One channel's slew: an exponential approach to its target. Each sample moves the distance left
// times dt / sec, scaled by the rise or fall rate multiplier, so the rate comes from the slew's
// own value. The value is a double: in float, a long glide's step falls below half an ulp of the
// value and the glide stops short of its target.
struct Slew {
    double out = 0.0;

    // Sets the value without gliding.
    void reset(float v) { out = v; }

    // Moves toward target by one sample of dt seconds and returns the new value. A sec at or
    // below consts::MIN_SEC is no glide: the value jumps to the target, so a glide turned on later
    // starts from the current value. riseMul scales the rate up, fallMul down.
    float process(float target, float sec, float riseMul, float fallMul, float dt);
};

}}} // namespace hi::dsp::glide
