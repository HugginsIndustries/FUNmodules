#include "Slew.hpp"
#include <cmath>

namespace hi { namespace dsp { namespace glide {

float knobToSec(float knob) {
    if (knob <= 0.f) return 0.f;
    const float lmin = std::log10(consts::MIN_SEC);
    const float lmax = std::log10(consts::MAX_SEC);
    const float x = knob < 1.f ? knob : 1.f;
    return std::pow(10.f, lmin + (lmax - lmin) * x);
}

float secToKnob(float sec) {
    sec = clamp(sec, consts::MIN_SEC, consts::MAX_SEC);
    const float lmin = std::log10(consts::MIN_SEC);
    const float lmax = std::log10(consts::MAX_SEC);
    return (std::log10(sec) - lmin) / (lmax - lmin);
}

float shapePower(float shape) {
    shape = clamp(shape, -1.f, 1.f);
    if (shape < 0.f) return 0.1f + (1.f + shape) * 0.9f;
    return 1.f + shape;
}

float Slew::process(float target, float sec, float risePower, float fallPower, float dt) {
    if (sec <= consts::MIN_SEC) {                          // no glide: follow the target
        out = target;
        return target;
    }
    const double gap = (double)target - out;
    if (gap == 0.0) return target;                         // landed: nothing to do
    const double power = gap > 0.0 ? risePower : fallPower;
    const double f = std::fabs(gap) / kSlewReferenceVolts;
    const double share = (double)dt / (double)sec;         // the share of the slew's time one sample lasts
    double left;                                           // the distance left after this sample, over the reference
    if (power == 1.0) {
        left = f - share;                                  // a constant rate, without the powers
    } else {
        const double g = std::pow(f, power) - share;
        left = g > 0.0 ? std::pow(g, 1.0 / power) : 0.0;
    }
    if (left <= 0.0) {                                     // the move ends on its target, never past it
        out = target;
        return target;
    }
    out = (double)target - (gap > 0.0 ? left : -left) * kSlewReferenceVolts;
    // Landed as it's heard: fully left the law's last distances are so small that near a non-zero target the value
    // rounds back to itself, and the move would never end
    if ((float)out == target) out = target;
    return (float)out;
}

}}} // namespace hi::dsp::glide
