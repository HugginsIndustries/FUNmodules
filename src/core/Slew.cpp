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

Curve Curve::forShape(float shape) {
    Curve c;
    c.k = kCurveExponent * (double)clamp(shape, -1.f, 1.f);
    c.invSpan = c.k == 0.0 ? 0.0 : 1.0 / std::expm1(c.k);
    return c;
}

double Curve::at(double p) const {
    return k == 0.0 ? p : std::expm1(k * p) * invSpan;
}

double Progress::advance(double d) {
    p += d;
    if (p + 0.5 * d >= 1.0) {                              // the sample nearest the end, whatever the rounding of d
        p = 1.0;
        return 1.0;
    }
    if (curve.k == 0.0) return p;                          // the straight line
    if (d != dp) { dp = d; stepGrowth = std::expm1(curve.k * d); }
    grown += stepGrowth + grown * stepGrowth;              // exp(k (p + d)) - 1, as (grown + 1)(stepGrowth + 1) - 1
    return grown * curve.invSpan;
}

float Slew::follow(float target, const Direction& rise, const Direction& fall, float dt) {
    const double gap = (double)target - out;
    const Direction& d = gap > 0.0 ? rise : fall;           // the direction the move goes
    if (d.sec <= consts::MIN_SEC) {                         // no glide: follow the target
        out = target;
        return target;
    }
    if (gap == 0.0) return target;                          // landed: nothing to do
    const double power = d.power;
    const double f = std::fabs(gap) / kSlewReferenceVolts;
    const double share = (double)dt / (double)d.sec;        // the share of the slew's time one sample lasts
    double left;                                            // the distance left after this sample, over the reference
    if (power == 1.0) {
        left = f - share;                                   // a constant rate, without the powers
    } else {
        const double g = std::pow(f, power) - share;
        left = g > 0.0 ? std::pow(g, 1.0 / power) : 0.0;
    }
    if (left <= 0.0) {                                      // the move ends on its target, never past it
        out = target;
        return target;
    }
    out = (double)target - (gap > 0.0 ? left : -left) * kSlewReferenceVolts;
    // Landed as it's heard: fully left the law's last distances are so small that near a non-zero target the value
    // rounds back to itself, and the move would never end
    if ((float)out == target) out = target;
    return (float)out;
}

float Slew::process(float t, const Direction& rise, const Direction& fall, float dt) {
    if (!rise.constant && !fall.constant) return follow(t, rise, fall, dt);

    // A jump, or the follower having moved the value since Constant time last left it
    const bool jump = out != lastOut || std::fabs(t - lastTarget) > kJumpVoltsPerSec * dt;
    lastTarget = t;
    // A jump in a constant direction starts a glide from the value over that direction's whole time, along its curve,
    // which it keeps; one in the follower's direction ends any glide
    if (jump) {
        const double g = (double)t - out;
        const Direction& d = g > 0.0 ? rise : fall;
        if (d.constant) {
            gap = g;
            if (g != 0.0) progress.start(d.curve);
            else progress.finish();
        } else {
            progress.finish();
        }
    }
    // A glide keeps its own direction, reading that direction's time every sample
    if (!progress.done()) {
        const Direction& d = gap > 0.0 ? rise : fall;
        if (d.constant) {
            // No glide time, from the jump or dropped mid-glide: land at once
            if (d.sec <= consts::MIN_SEC) {
                progress.finish();
                out = lastOut = t;
                return t;
            }
            const double share = progress.advance((double)dt / (double)d.sec);
            out = lastOut = (double)t - gap * (1.0 - share);
            return (float)out;
        }
        progress.finish();                                  // its Constant time turned off: the follower carries on
    }
    // No glide: on the target, or in a constant direction, follow the target; in the follower's direction, follow it
    // by the follower's law
    const double g = (double)t - out;
    if (g == 0.0 || (g > 0.0 ? rise : fall).constant) {
        out = lastOut = t;
        return t;
    }
    return follow(t, rise, fall, dt);
}

}}} // namespace hi::dsp::glide
