#pragma once
// Vibrato: each channel's vibrato, added to its output after the quantizer (Vibrato in docs/design.md), with no Rack
// dependency, so core_tests checks it. It holds each channel's onset delay over an Oscillator, which keeps the phase
// and reads its sine, and the engine restarts it at each of the channel's note changes (QuantaEngine). Inline, since
// the engine runs it for every channel on every sample while vibrato is on.
#include "ChannelKnobs.hpp"
#include "Oscillator.hpp"
#include "QuantaSettings.hpp"

namespace hi { namespace dsp {

// One channel's vibrato knobs this sample (ChannelKnob), which the engine runs only while the Rate is above 0.
struct VibratoKnobs {
    float rateHz = ChannelKnob::defaultValue(ChannelKnob::Rate);          // in Hz
    float depthCents = ChannelKnob::defaultValue(ChannelKnob::Depth);     // how far it moves the pitch each way, in cents
    float delaySec = ChannelKnob::defaultValue(ChannelKnob::Delay);       // its onset after each note change, in seconds
};

struct Vibrato {
    Oscillator osc;                         // each channel's cycle
    double sinceRestart[kChannelCount] = {}; // seconds since the channel's last restart, while its delay counts
    bool started[kChannelCount] = {};       // whether the channel's delay has passed since its last restart

    // Starts channel c's delay again, and its cycle at 0 once the delay passes, so the note starts on pitch.
    void restart(int c) {
        osc.reset(c);
        sinceRestart[c] = 0.0;
        started[c] = false;
    }
    void restartAll() { for (int c = 0; c < kChannelCount; ++c) restart(c); }

    // Channel c's vibrato for this sample, in volts, then one sample of sampleTime seconds on: 0 until its delay has
    // passed since its last restart, then the sine of its cycle at the rate, times the depth each way. Once started
    // it runs until its next restart, so a longer delay set while it plays applies from the next note.
    float process(int c, const VibratoKnobs& s, float sampleTime) {
        if (!started[c]) {
            if (sinceRestart[c] < (double)s.delaySec) {
                sinceRestart[c] += (double)sampleTime;
                return 0.f;
            }
            started[c] = true;
        }
        const float v = osc.sine(c);
        osc.advance(c, s.rateHz, sampleTime);
        return v * s.depthCents * (1.f / 1200.f);
    }
};

}} // namespace hi::dsp
