#pragma once
// Gate: a gate output's state, high for a set length once fired, as each of PolyQuanta's CHANGE 1-8 sends one at each of
// its channel's note changes (Change gates in docs/design.md), with no Rack dependency, so core_tests checks it and any
// module holds one for each channel of a gate or trigger output. Inline, since a module runs it for every channel on
// every sample.

namespace hi { namespace dsp {

// A gate is 10 V, as Rack's voltage standards give one (https://vcvrack.com/manual/VoltageStandards)
static constexpr float kGateVolts = 10.f;
// How long a gate fired while high drops before it rises again, so the rise an envelope starts on comes at every fire.
// Rack's voltage standards set no shortest time low; 1 ms is the length they give a trigger.
static constexpr double kRetriggerGapSec = 1e-3;

struct Gate {
    double gap = 0.0;                       // seconds left of the drop before a gate fired while high rises
    double sinceRise = 0.0;                 // seconds high since it rose
    bool on = false;                        // whether it's high, or rises once its gap ends
    bool wasHigh = false;                   // whether its last sample was high

    // Fires the gate for a whole length: it rises on the next sample, or, if its last sample was high, after a drop of
    // kRetriggerGapSec, so it falls between the two. A fire during the drop leaves the drop and starts the length
    // after it again.
    void fire() {
        if (wasHigh) gap = kRetriggerGapSec;
        on = true;
        sinceRise = 0.0;
    }
    // Whether the gate is high this sample, then one sample of sampleTime seconds on, for a gate `lengthSec` long. The
    // length is read on every sample against the time since the rise, so a length shortened while the gate is high
    // ends it once that time has passed, and one lengthened keeps it high. Its time is counted in double, since a long
    // gate adds up many samples: it's never shorter than its length and at most a sample longer.
    bool process(float sampleTime, float lengthSec) {
        bool high = false;
        if (on) {
            if (gap > 0.0) gap -= sampleTime;
            else if (sinceRise < lengthSec) { sinceRise += sampleTime; high = true; }
            else on = false;
        }
        wasHigh = high;
        return high;
    }
    // Ends the gate at once, its drop included.
    void reset() { on = false; gap = 0.0; wasHigh = false; }
};

}} // namespace hi::dsp
