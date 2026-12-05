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
    sec = std::fmax(std::fmin(sec, consts::MAX_SEC), consts::MIN_SEC);
    const float lmin = std::log10(consts::MIN_SEC);
    const float lmax = std::log10(consts::MAX_SEC);
    return (std::log10(sec) - lmin) / (lmax - lmin);
}

float shapeRateMul(float shape) {
    if (std::fabs(shape) < 1e-6f) return 1.f;
    if (shape < 0.f) {
        const float k = 8.f * -shape;
        return std::expm1(k) / k;
    }
    const float k = 6.f * shape;
    return (1.f + 0.5f * k) / (1.f + k);
}

float Slew::process(float target, float sec, float riseMul, float fallMul, float dt) {
    if (sec <= consts::MIN_SEC) {
        out = target;
        return target;
    }
    const double err = (double)target - out;
    const double step = std::fabs(err) * (double)dt / (double)sec * (double)(err > 0.0 ? riseMul : fallMul);
    out = err > 0.0 ? std::fmin(out + step, (double)target) : std::fmax(out - step, (double)target);
    return (float)out;
}

}}} // namespace hi::dsp::glide
