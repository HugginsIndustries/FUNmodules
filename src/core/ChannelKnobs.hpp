#pragma once
// ChannelKnobs: the 16 knobs of a channel's block, in its reading order, and each one's default, which the engine's
// per-call struct starts from and a module registers its knobs with, so an engine nobody sets up plays as a new
// module does. The order is the one a MOD input's poly channels follow, channel k to knob k (MOD inputs in
// docs/design.md): the top row, STEP first so a mono cable moves the steps, the slew row, then the vibrato's two rows.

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
        Rate,       // the vibrato's rate, in Hz, off at 0 (Vibrato)
        Depth,      // the vibrato's depth, in cents each way
        Offset,     // where the vibrato's wobble sits
        Delay,      // the vibrato's onset after each note change, in seconds
        Swell,      // the vibrato's time to grow to its full depth, in seconds
        Wave,       // the vibrato's wave: 0 sine, 1 triangle, 2 square
        Width,      // the vibrato wave's climb's share of its cycle
        Drift,      // the most each vibrato cycle's length varies at random
        Count
    };

    // Knob k's default: 100% strength, a 20-cent depth and a half width, and 0 for every other knob, so a new channel
    // plays its input's nearest note with no glide, no detune and no vibrato.
    static float defaultValue(int k) {
        return k == Strength ? 1.f : k == Depth ? 20.f : k == Width ? 0.5f : 0.f;
    }

    // Whether knob k plays yet, and so has its "Apply to ▸": every knob but the vibrato's shape knobs, OFFSET, SWELL,
    // WAVE, WIDTH and DRIFT, which do nothing yet.
    static bool plays(int k) { return k != Offset && k != Swell && k != Wave && k != Width && k != Drift; }
};

}} // namespace hi::dsp
