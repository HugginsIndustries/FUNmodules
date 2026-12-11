#pragma once
// Slew: PolyQuanta's per-channel slew stage, the CURVE knobs' powers and Constant time's curves, and the TIME knobs'
// taper, with no Rack dependency so core_tests can drive them.
#include "PolyQuantaCore.hpp"

namespace hi { namespace dsp { namespace glide {

// Slew time in seconds, the time an octave's move takes, for a TIME knob in [0, 1]: 0 at the knob's minimum, so a
// knob at 0 adds no glide, and above it exponential from consts::MIN_SEC to consts::MAX_SEC.
float knobToSec(float knob);
// The knob position for a slew time; times at or below consts::MIN_SEC give 0.
float secToKnob(float sec);

// knobToSec() for one knob, recomputed only when the knob moves, since the engine reads every TIME knob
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

// The power of the slew's law for a rise or fall CURVE knob in [-1, 1], as RiseFallShapedSlewLimiter::shape maps it:
// 1 at 0, a constant rate, falling to 0.1 fully left, which starts fast and finishes slow, and rising to 2 fully
// right, which starts slow and finishes fast.
float shapePower(float shape);

// Constant time (Slew options in docs/design.md): each move takes the slew's time whatever its distance, along the
// curve its CURVE knob gives it. A glide keeps the curve it started with.

// The curve's exponent at a shape of ±1, which sets how steep the shapes get: at half its time a glide at -1 has
// covered 88% of its distance and one at +1 12%.
static constexpr double kCurveExponent = 4.0;

// The curve a CURVE knob in [-1, 1] gives a Constant time glide: the share of the way from where the glide started to
// its target covered at progress p of the slew's time, 0 at the start and 1 at the end. It's expm1(k p) / expm1(k) with
// k = kCurveExponent * shape, the exponential curves synth envelopes use: a straight line at 0, fast and then slowing
// below 0, and slow and then speeding up above 0, its mirror image, as Shape curves in docs/design.md turns the
// follower's shapes.
struct Curve {
    double k = 0.0;                        // the exponent; 0 is the straight line
    double invSpan = 0.0;                  // 1 / expm1(k), or 0 for the straight line

    static Curve forShape(float shape);
    // The share covered at progress p, from 0 to 1.
    double at(double p) const;
};

// One CURVE knob's power for the follower, shapePower(), and its curve for Constant time, Curve::forShape(),
// recomputed only when the knob moves, since the engine reads every channel's CURVE knobs on every sample, each power
// is an out-of-line call and each curve an expm1.
struct KnobCurve {
    float shape = 0.f;                     // the knob the cached power and curve are for; the defaults are a shape of 0's
    float power = 1.f;                     // shapePower(shape)
    Curve curve;                           // Curve::forShape(shape)

    const KnobCurve& get(float s) {
        if (s != shape) { shape = s; power = shapePower(s); curve = Curve::forShape(s); }
        return *this;
    }
};

// A glide's progress along the curve it started with, advanced one sample at a time: 0 where the glide starts, and 1
// from the sample nearest the end of the slew's time. advance() gives the curve's value, Curve::at's within rounding,
// keeping exp(k p) - 1 up to date with one multiply-add a sample. A glide keeps the last glide's step growth when its
// curve is the same, so only a new slew time or a glide on another curve costs an expm1.
struct Progress {
    double p = 1.0;                        // the progress; a glide that hasn't started counts as ended
    Curve curve;                           // the curve the glide started with, which it keeps to its end
    double grown = 0.0;                    // exp(k p) - 1
    double dp = 0.0;                       // the progress the last sample added, and exp(k dp) - 1 for it
    double stepGrowth = 0.0;

    void start(const Curve& c) {
        p = 0.0;
        grown = 0.0;
        if (c.k != curve.k) dp = 0.0;      // another curve works its step growth out afresh
        curve = c;
    }
    void finish() { p = 1.0; }
    bool done() const { return p >= 1.0; }

    // Adds progress d and returns the curve's value there, 1 once the glide has ended.
    double advance(double d);
};

// A Constant time slew's jump, in volts a second: its target moving faster than this, as every note change does at
// about 4,000 V/s even for a semitone, starts a new glide, and slower movement, such as a vibrato or an LFO, passes
// straight through. 40 V/s is a cent a sample at 48 kHz, set in volts a second so it holds at any engine rate.
static constexpr float kJumpVoltsPerSec = 40.f;

// One direction of a channel's slew, its rise or its fall, each with its own time, Constant time and curve (Rise and
// fall per channel in docs/design.md).
struct Direction {
    float sec = 0.f;                       // its time: an octave's move with Constant time off, every move's with it on;
                                           // at or below consts::MIN_SEC no glide (Zero slew)
    bool constant = true;                  // its Constant time (Slew options)
    float power = 1.f;                     // the follower's power for its curve, shapePower()
    Curve curve;                           // Constant time's curve for its curve, Curve::forShape()
};

// One channel's slew, which follows its target every sample (Shape curves in docs/design.md), or with Constant time on
// glides over the slew's time (Slew options). The follower takes the distance left, d, as f = d / kSlewReferenceVolts,
// raises it to the power, takes away the share of the slew's time the sample lasts, floored at 0, and takes the power's
// root again: the value moves toward the target by kSlewReferenceVolts times the difference, never past it. So a move
// of d takes the slew's time times (d / kSlewReferenceVolts)^power, and the follower keeps no record of where a move
// started. The value is a double, so a long move's last steps aren't lost to a float's rounding.
struct Slew {
    double out = 0.0;                      // the value
    // Constant time's glide, which the follower leaves alone, so its every sample costs nothing more
    double lastOut = 0.0;                  // the value Constant time last left, which only the follower moves
    float lastTarget = 0.f;                // the last sample's target, which a jump moves away from
    double gap = 0.0;                      // the target minus the value when the glide started
    Progress progress;                     // the glide's progress, ended once it has landed

    // Sets the value without gliding, on its target.
    void reset(float v) { out = v; lastOut = v; lastTarget = v; gap = 0.0; progress.finish(); }

    // Moves the value toward target by one sample of dt seconds and returns it. The rise applies while the target is
    // above the value and the fall while it's below, each with its own time; a direction's time at or below
    // consts::MIN_SEC is no glide, so the value follows the target that way at once (Zero slew), and a glide turned on
    // later starts from the current value.
    //
    // A direction with Constant time off is the follower, with its power. One with it on glides: a jump of the target
    // in its direction starts a glide from the value to the target, along its curve, landing on the sample nearest its
    // time. Between jumps the target's own movement goes straight to the value, while the gap left at the jump closes
    // along the curve, which the glide keeps to its end. A glide keeps its direction's time, so a time that changes
    // during it changes the speed of the rest of it, and a time at or below consts::MIN_SEC lands it at once.
    //
    // With one direction constant and the other the follower, a jump picks by its direction: a glide that turns into
    // the follower's direction carries on as the follower from the value, and a follower's move that turns into the
    // constant direction starts a glide from the value over that direction's whole time. A value the follower has moved
    // counts as a jump, so Constant time turned on mid-move glides on from the value over the whole time, and a glide
    // the follower took over, or whose direction's Constant time is turned off, isn't resumed.
    float process(float target, const Direction& rise, const Direction& fall, float dt);

private:
    // The follower's step toward target, which leaves Constant time's glide alone.
    float follow(float target, const Direction& rise, const Direction& fall, float dt);
};

}}} // namespace hi::dsp::glide
