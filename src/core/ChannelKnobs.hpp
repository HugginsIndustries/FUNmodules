#pragma once
// ChannelKnobs: the 16 knobs of a channel's block, in its reading order, and each one's default, its ends and whether it
// snaps, which the engine's per-call struct starts from and a module registers its knobs with, so an engine nobody sets
// up plays as a new module does, and how CV moves each knob, which the engine plays and a knob's ring shows. The order
// is the one a MOD input's poly channels follow, channel k to knob k (MOD inputs in docs/design.md): the top row, STEP
// first so a mono cable moves the steps, the slew row, then the vibrato's two rows.
#include <algorithm>
#include <cmath>

namespace hi { namespace dsp {

struct ChannelKnob {
    enum : int {
        Step,       // the offset, in periods of the tuning, playing its nearest step (Offsets in steps)
        Octave,     // the shift, in whole periods (Period shift)
        Strength,   // the quantize strength (Quantize strength)
        Detune,     // cents after the quantizer (Detune)
        RiseTime,   // the rise's time, on the TIME knobs' taper (glide::knobToSec)
        RiseCurve,  // the rise's curve (Shape curves)
        FallTime,   // the fall's time, as the rise's
        FallCurve,  // the fall's curve, as the rise's
        Rate,       // the vibrato's rate: the knob's turn, off at 0, played in Hz through its log taper (rateKnobHz in
                    // Vibrato.hpp)
        Depth,      // the vibrato's depth, the farthest it moves the pitch from the note: the knob's turn, played in
                    // cents or steps through its taper (depthKnobCents and depthKnobSteps in Vibrato.hpp)
        Offset,     // where the vibrato's wobble sits
        Delay,      // the vibrato's onset after each note change, in seconds
        Swell,      // the vibrato's time to grow to its full depth, in seconds
        Wave,       // the vibrato's wave: 0 sine, 1 triangle, 2 square
        Width,      // the vibrato wave's climb's share of its cycle
        Drift,      // the most each vibrato cycle's length varies at random
        Count
    };

    // Knob k's default: 100% strength, a 20-cent depth, the turn whose square is a fifteenth, 20 of DEPTH's 300 cents,
    // and a half width, and 0 for every other knob, so a new channel plays its input's nearest note with no glide, no
    // detune and no vibrato.
    static float defaultValue(int k) {
        return k == Strength ? 1.f : k == Depth ? 0.2581989f : k == Width ? 0.5f : 0.f;
    }

    // Knob k's ends, which a module registers it with and a MOD input's CV stops at (MOD inputs in docs/design.md):
    // STEP one period either way, OCTAVE 5 periods, DETUNE 100 cents, DELAY and SWELL 2 s, WAVE its 3 waves, DRIFT
    // 50%, the curves and OFFSET -1 to 1, and the rest 0 to 1.
    static float minValue(int k) {
        return k == Step || k == RiseCurve || k == FallCurve || k == Offset ? -1.f
             : k == Octave ? -5.f : k == Detune ? -100.f : 0.f;
    }
    static float maxValue(int k) {
        return k == Octave ? 5.f : k == Detune ? 100.f : k == Delay || k == Swell || k == Wave ? 2.f
             : k == Drift ? 0.5f : 1.f;
    }
    // Whether knob k snaps to whole values, playing and showing its nearest one: OCTAVE's periods and WAVE's waves.
    static bool snaps(int k) { return k == Octave || k == Wave; }
    // Value v of knob k at the place it plays: its nearest whole value for a knob that snaps, and v for the rest.
    static float snapped(int k, float v) { return snaps(k) ? std::round(v) : v; }
    // The knob whose 0, as played, leaves knob k doing nothing, which turns k's ring dark (Knob rings in docs/design.md): RATE
    // for the vibrato's other knobs, since a rate of 0 turns the vibrato off, and its direction's TIME for a curve,
    // since a move of no time has no shape; -1 for the rest.
    static int switchedOffBy(int k) {
        return k == RiseCurve ? RiseTime : k == FallCurve ? FallTime : k > Rate && k < Count ? Rate : -1;
    }

    // Knob k's travel for a volt of CV, a tenth of its range, so 10 V moves it from end to end.
    static float perVolt(int k) { return (maxValue(k) - minValue(k)) / 10.f; }
    // A knob's setting moved by `volts` of CV at `perVolt` of its travel a volt, stopping at its ends `lo` and `hi`. The
    // engine runs it on every knob of every channel with each knob's figures kept in arrays, where std::min and std::max
    // vectorize and a limit written with comparisons compiles to branches that don't.
    static float moved(float setting, float volts, float perVolt, float lo, float hi) {
        return std::min(std::max(setting + volts * perVolt, lo), hi);
    }
    // Knob k's setting moved by `volts` of CV, at the place it plays: stopping at its ends, and snapped for a knob that
    // snaps.
    static float withCv(int k, float setting, float volts) {
        return snapped(k, moved(setting, volts, perVolt(k), minValue(k), maxValue(k)));
    }
};

}} // namespace hi::dsp
