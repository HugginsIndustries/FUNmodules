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
};

}} // namespace hi::dsp
